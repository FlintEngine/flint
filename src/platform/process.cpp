// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/platform/process.h"

#include "internal/windows-command-line.h"

#include <utility>

#ifdef _WIN32
  #include <Windows.h>
#else
  #include <cerrno>

  #include <sys/types.h>
  #include <sys/wait.h>
  #include <unistd.h>
#endif

namespace Flint {
  struct Process::Impl {
#ifdef _WIN32
      PROCESS_INFORMATION processInfo{};

      ~Impl() {
        closeHandles();
      }

      void closeHandles() {
        if (processInfo.hThread) {
          CloseHandle(processInfo.hThread);
        }

        if (processInfo.hProcess) {
          CloseHandle(processInfo.hProcess);
        }

        processInfo = {};
      }
#else
      pid_t processId = -1;
#endif

      bool               running = false;
      std::optional<int> result;
  };

  Process::Process()
    : m_impl(std::make_unique<Impl>()) {
  }

  Process::~Process() = default;

  Process::Process(Process &&) noexcept = default;

  Process &Process::operator=(Process &&) noexcept = default;

  bool Process::start(const std::filesystem::path    &executable,
                      const std::vector<std::string> &arguments,
                      const std::filesystem::path    &workingDirectory) {
    if (m_impl->running) {
      return false;
    }

    m_impl->result.reset();

#ifdef _WIN32

    std::wstring commandLine = Internal::escapeWindowsArgument(executable.wstring());

    for (const auto &argument : arguments) {
      commandLine += L" ";
      std::wstring wideArgument = std::filesystem::path(argument).wstring();
      commandLine += Internal::escapeWindowsArgument(wideArgument);
    }

    STARTUPINFOW startupInfo{};
    startupInfo.cb = sizeof(startupInfo);

    PROCESS_INFORMATION processInfo{};

    const std::wstring workingDirectoryString = workingDirectory.empty()
                                                    ? std::wstring{}
                                                    : workingDirectory.wstring();

    const BOOL created = CreateProcessW(
        executable.c_str(), commandLine.data(), nullptr, nullptr, FALSE, 0, nullptr,
        workingDirectoryString.empty() ? nullptr : workingDirectoryString.c_str(), &startupInfo,
        &processInfo);

    if (!created) {
      return false;
    }

    m_impl->processInfo = processInfo;
    m_impl->running = true;

    return true;

#else

    std::vector<std::string> argumentStorage;
    argumentStorage.reserve(arguments.size() + 1);

    argumentStorage.emplace_back(executable.string());

    for (const auto &argument : arguments) {
      argumentStorage.emplace_back(argument);
    }

    std::vector<char *> argumentPointers;
    argumentPointers.reserve(argumentStorage.size() + 1);

    for (auto &argument : argumentStorage) {
      argumentPointers.push_back(argument.data());
    }

    argumentPointers.push_back(nullptr);

    const std::string workingDirectoryString = workingDirectory.string();

    const pid_t processId = fork();

    if (processId < 0) {
      return false;
    }

    if (processId == 0) {
      if (!workingDirectoryString.empty() && chdir(workingDirectoryString.c_str()) != 0) {
        _exit(126);
      }

      execvp(argumentPointers.front(), argumentPointers.data());

      _exit(127);
    }

    m_impl->processId = processId;
    m_impl->running = true;

    return true;

#endif
  }

  bool Process::start(const ProcessCommand &command) {
    return start(command.executable, command.arguments, command.workingDirectory);
  }

  void Process::update() {
    if (!m_impl->running) {
      return;
    }

#ifdef _WIN32

    const DWORD result = WaitForSingleObject(m_impl->processInfo.hProcess, 0);

    if (result == WAIT_TIMEOUT) {
      return;
    }

    if (result != WAIT_OBJECT_0) {
      return;
    }

    DWORD exitCode = 0;

    if (!GetExitCodeProcess(m_impl->processInfo.hProcess, &exitCode)) {
      return;
    }

    m_impl->closeHandles();

    m_impl->running = false;
    m_impl->result = static_cast<int>(exitCode);

#else

    int status = 0;

    const pid_t result = waitpid(m_impl->processId, &status, WNOHANG);

    if (result == 0) {
      return;
    }

    if (result < 0) {
      if (errno == EINTR) {
        return;
      }

      m_impl->processId = -1;
      m_impl->running = false;
      m_impl->result = -1;

      return;
    }

    m_impl->processId = -1;
    m_impl->running = false;

    if (WIFEXITED(status)) {
      m_impl->result = WEXITSTATUS(status);

      return;
    }

    if (WIFSIGNALED(status)) {
      m_impl->result = 128 + WTERMSIG(status);

      return;
    }

    m_impl->result = -1;

#endif
  }

  bool Process::isRunning() const {
    return m_impl->running;
  }

  std::optional<int> Process::exitCode() const {
    return m_impl->result;
  }
}
