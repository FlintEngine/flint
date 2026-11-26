// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio

#include "flint/platform/process.h"

#include <chrono>
#include <thread>

#include <doctest.h>

#ifndef _WIN32

  #include <cerrno>
  #include <csignal>
  #include <filesystem>
  #include <fstream>

  #include <sys/types.h>
  #include <unistd.h>

#endif

using namespace std::chrono_literals;

namespace {

  bool waitUntil(const auto &predicate, std::chrono::milliseconds timeout = 1000ms) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;

    do {
      if (predicate()) {
        return true;
      }

      std::this_thread::sleep_for(10ms);
    } while (std::chrono::steady_clock::now() < deadline);

    return predicate();
  }

#ifdef _WIN32

  Flint::ProcessCommand makeWindowsTreeCommand(
      Flint::ProcessCompletion completion = Flint::ProcessCompletion::ProcessTree) {
    return {
        .executable = "cmd.exe",
        // clang-format off
        .arguments = {
          "/D",
          "/S",
          "/C",
          "start /B ping.exe 127.0.0.1 -n 6 >NUL & "
          "ping.exe 127.0.0.1 -n 2 >NUL & "
          "exit /B 0",
        },
        // clang-format on
        .workingDirectory = {},
        .completion = completion,
    };
  }

#else

  bool processExists(pid_t pid) {
    if (pid <= 0) {
      return false;
    }

    errno = 0;

    if (kill(pid, 0) == 0) {
      return true;
    }

    return errno == EPERM;
  }

  pid_t readPid(const std::filesystem::path &path) {
    std::ifstream file(path);

    pid_t pid = -1;
    file >> pid;

    return pid;
  }

  std::filesystem::path makePidFile(const char *name) {
    return std::filesystem::temp_directory_path() /
           (std::string("flint-") + name + "-" + std::to_string(getpid()) + ".pid");
  }

#endif

}

#ifdef _WIN32

TEST_CASE("ProcessTree waits for descendants after root exits") {
  Flint::Process process;

  auto command = makeWindowsTreeCommand(Flint::ProcessCompletion::ProcessTree);

  REQUIRE(process.start(command));

  REQUIRE(waitUntil(
      [&] {
        process.update();
        return process.exitCode().has_value();
      },
      3000ms));

  CHECK(process.isRunning());

  process.terminate(500ms);

  CHECK_FALSE(process.isRunning());
}

TEST_CASE("RootProcess completes when root exits before descendants") {
  Flint::Process process;

  auto command = makeWindowsTreeCommand(Flint::ProcessCompletion::RootProcess);

  REQUIRE(process.start(command));

  const bool completed = waitUntil(
      [&] {
        process.update();
        return !process.isRunning();
      },
      3000ms);

  REQUIRE(completed);
  CHECK_FALSE(process.isRunning());

  REQUIRE(process.exitCode().has_value());
  CHECK(*process.exitCode() == 0);
}

TEST_CASE("Rejected start does not change active process completion policy") {
  Flint::Process process;

  auto treeCommand = makeWindowsTreeCommand(Flint::ProcessCompletion::ProcessTree);

  REQUIRE(process.start(treeCommand));

  Flint::ProcessCommand rejectedCommand{
      .executable = "cmd.exe",
      .arguments = {"/C", "exit 0"},
      .workingDirectory = {},
      .completion = Flint::ProcessCompletion::RootProcess,
  };

  CHECK_FALSE(process.start(rejectedCommand));

  REQUIRE(waitUntil(
      [&] {
        process.update();
        return process.exitCode().has_value();
      },
      3000ms));

  CHECK(process.isRunning());

  process.terminate(500ms);

  CHECK_FALSE(process.isRunning());
}

#else

TEST_CASE("Process retains ownership when root exits before descendant") {
  const auto pidFile = makePidFile("process-group");
  std::filesystem::remove(pidFile);

  pid_t childPid = -1;

  {
    Flint::Process process;

    const std::string command = "sleep 30 & echo $! > " + pidFile.string() + "; exit 0";

    REQUIRE(process.start("/bin/sh", {"-c", command}, {}));

    REQUIRE(waitUntil([&] { return std::filesystem::exists(pidFile); }));

    childPid = readPid(pidFile);
    REQUIRE(childPid > 0);
    REQUIRE(processExists(childPid));

    const auto deadline = std::chrono::steady_clock::now() + 250ms;

    while (std::chrono::steady_clock::now() < deadline) {
      process.update();
      std::this_thread::sleep_for(10ms);
    }

    CHECK(process.isRunning());
    CHECK(processExists(childPid));
  }

  const bool childGone = waitUntil([&] { return !processExists(childPid); }, 1000ms);

  CHECK(childGone);

  if (!childGone && childPid > 0) {
    kill(childPid, SIGKILL);
  }

  std::filesystem::remove(pidFile);
}

TEST_CASE("RootProcess completes when root exits before descendants") {
  const auto pidFile = makePidFile("root-process");
  std::filesystem::remove(pidFile);

  Flint::Process process;

  const std::string command = "sleep 30 & echo $! > " + pidFile.string() + "; exit 37";

  Flint::ProcessCommand processCommand{
      .executable = "/bin/sh",
      .arguments = {"-c", command},
      .workingDirectory = {},
      .completion = Flint::ProcessCompletion::RootProcess,
  };

  REQUIRE(process.start(processCommand));
  REQUIRE(waitUntil([&] { return std::filesystem::exists(pidFile); }));

  const pid_t childPid = readPid(pidFile);
  REQUIRE(childPid > 0);
  REQUIRE(processExists(childPid));

  REQUIRE(waitUntil(
      [&] {
        process.update();
        return !process.isRunning();
      },
      3000ms));

  REQUIRE(process.exitCode().has_value());
  CHECK(*process.exitCode() == 37);

  CHECK(waitUntil([&] { return !processExists(childPid); }));

  std::filesystem::remove(pidFile);
}

TEST_CASE("Process escalates to SIGKILL when descendant ignores SIGTERM") {
  const auto pidFile = makePidFile("process-sigkill");
  std::filesystem::remove(pidFile);

  Flint::Process process;

  const std::string command = "/bin/sh -c '"
                              "trap \"\" TERM; "
                              "echo $$ > " +
                              pidFile.string() +
                              "; "
                              "while :; do sleep 1; done"
                              "' & "
                              "exit 0";

  REQUIRE(process.start("/bin/sh", {"-c", command}, {}));

  REQUIRE(waitUntil([&] { return std::filesystem::exists(pidFile); }));

  const pid_t childPid = readPid(pidFile);

  REQUIRE(childPid > 0);
  REQUIRE(processExists(childPid));

  const auto deadline = std::chrono::steady_clock::now() + 250ms;

  while (std::chrono::steady_clock::now() < deadline) {
    process.update();
    std::this_thread::sleep_for(10ms);
  }

  REQUIRE(process.isRunning());

  REQUIRE(kill(childPid, SIGTERM) == 0);

  std::this_thread::sleep_for(50ms);

  REQUIRE(processExists(childPid));

  process.terminate(100ms);

  const bool childGone = waitUntil([&] { return !processExists(childPid); }, 1000ms);

  CHECK(childGone);
  CHECK_FALSE(process.isRunning());

  if (!childGone && childPid > 0) {
    kill(childPid, SIGKILL);
  }

  std::filesystem::remove(pidFile);
}

#endif
