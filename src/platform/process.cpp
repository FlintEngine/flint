// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/platform/process.h"

#include "internal/windows-command-line.h"

#include <chrono>
#include <thread>
#include <utility>

#ifdef _WIN32
  #include <Windows.h>
#else
  #include <cerrno>
  #include <csignal>

  #include <spawn.h>
  #include <sys/types.h>
  #include <sys/wait.h>
  #include <unistd.h>

extern char **environ;
#endif

namespace Flint {

  struct Process::Impl {
#ifdef _WIN32
      PROCESS_INFORMATION processInfo{};
      HANDLE              job = nullptr;

      void closeProcessHandles() {
        if (processInfo.hThread) {
          CloseHandle(processInfo.hThread);
        }
        if (processInfo.hProcess) {
          CloseHandle(processInfo.hProcess);
        }
        processInfo = {};
      }

      void closeJob() {
        if (job) {
          CloseHandle(job);
          job = nullptr;
        }
      }
#else
      pid_t processId = -1;

      void recordStatus(int status) {
        if (WIFEXITED(status)) {
          result = WEXITSTATUS(status);
        } else if (WIFSIGNALED(status)) {
          result = 128 + WTERMSIG(status);
        } else {
          result = -1;
        }
      }
#endif

      bool               running = false;
      std::optional<int> result;

      ~Impl() {
        terminate(std::chrono::milliseconds(2000));
#ifdef _WIN32
        closeProcessHandles();
        closeJob();
#endif
      }

      void terminate(std::chrono::milliseconds timeout) {
        if (!running) {
          return;
        }

#ifdef _WIN32
        TerminateJobObject(job, 1);

        const auto waitMs = static_cast<DWORD>(timeout.count());

        if (WaitForSingleObject(processInfo.hProcess, waitMs) == WAIT_OBJECT_0) {
          DWORD exitCode = 0;
          if (GetExitCodeProcess(processInfo.hProcess, &exitCode)) {
            result = static_cast<int>(exitCode);
          }
        }

        closeProcessHandles();
        closeJob();
#else
        const auto reapWithin = [&](std::chrono::milliseconds limit) {
          const auto deadline = std::chrono::steady_clock::now() + limit;

          do {
            int         status = 0;
            const pid_t reaped = waitpid(processId, &status, WNOHANG);

            if (reaped == processId) {
              recordStatus(status);
              return true;
            }
            if (reaped < 0 && errno != EINTR) {
              return true;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(10));
          } while (std::chrono::steady_clock::now() < deadline);

          return false;
        };

        kill(-processId, SIGTERM);

        if (!reapWithin(timeout)) {
          kill(-processId, SIGKILL);
          reapWithin(std::chrono::milliseconds(500));
        }

        processId = -1;
#endif

        running = false;
      }
  };

  Process::Process()
    : m_impl(std::make_unique<Impl>()) {
  }

  Process::~Process() = default;

  Process::Process(Process &&) noexcept = default;

  Process &Process::operator=(Process &&) noexcept = default;

  void Process::terminate(std::chrono::milliseconds timeout) {
    if (m_impl) {
      m_impl->terminate(timeout);
    }
  }

  bool Process::start(const std::filesystem::path    &executable,
                      const std::vector<std::string> &arguments,
                      const std::filesystem::path    &workingDirectory) {
    if (!m_impl || m_impl->running) {
      return false;
    }

    m_impl->result.reset();

#ifdef _WIN32

    std::wstring commandLine = Internal::escapeWindowsArgument(executable.wstring());

    for (const auto &argument : arguments) {
      commandLine += L" ";
      commandLine += Internal::escapeWindowsArgument(std::filesystem::path(argument).wstring());
    }

    STARTUPINFOW startupInfo{};
    startupInfo.cb = sizeof(startupInfo);

    PROCESS_INFORMATION processInfo{};

    const std::wstring workingDirectoryString = workingDirectory.empty()
                                                    ? std::wstring{}
                                                    : workingDirectory.wstring();

    HANDLE job = CreateJobObjectW(nullptr, nullptr);

    if (!job) {
      return false;
    }

    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits))) {
      CloseHandle(job);
      return false;
    }
    const BOOL created = CreateProcessW(
        executable.c_str(), commandLine.data(), nullptr, nullptr, FALSE, CREATE_SUSPENDED, nullptr,
        workingDirectoryString.empty() ? nullptr : workingDirectoryString.c_str(), &startupInfo,
        &processInfo);

    if (!created) {
      CloseHandle(job);
      return false;
    }

    if (!AssignProcessToJobObject(job, processInfo.hProcess)) {
      TerminateProcess(processInfo.hProcess, 1);
      CloseHandle(processInfo.hThread);
      CloseHandle(processInfo.hProcess);
      CloseHandle(job);
      return false;
    }

    if (ResumeThread(processInfo.hThread) == static_cast<DWORD>(-1)) {
      TerminateJobObject(job, 1);
      CloseHandle(processInfo.hThread);
      CloseHandle(processInfo.hProcess);
      CloseHandle(job);
      return false;
    }

    m_impl->processInfo = processInfo;
    m_impl->job = job;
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

    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);

    if (!workingDirectoryString.empty()) {
      posix_spawn_file_actions_addchdir_np(&actions, workingDirectoryString.c_str());
    }

    posix_spawnattr_t attributes;
    posix_spawnattr_init(&attributes);
    posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETPGROUP);
    posix_spawnattr_setpgroup(&attributes, 0);

    pid_t     processId = -1;
    const int error = posix_spawnp(&processId, argumentPointers.front(), &actions, &attributes,
                                   argumentPointers.data(), environ);

    posix_spawn_file_actions_destroy(&actions);
    posix_spawnattr_destroy(&attributes);

    if (error != 0) {
      return false;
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
    if (!m_impl || !m_impl->running) {
      return;
    }

#ifdef _WIN32

    const DWORD waitResult = WaitForSingleObject(m_impl->processInfo.hProcess, 0);

    if (waitResult == WAIT_TIMEOUT) {
      return;
    }

    if (waitResult != WAIT_OBJECT_0) {
      m_impl->result = -1;
      m_impl->running = false;
      m_impl->closeProcessHandles();
      m_impl->closeJob();
      return;
    }

    DWORD exitCode = 0;

    if (!GetExitCodeProcess(m_impl->processInfo.hProcess, &exitCode)) {
      m_impl->result = -1;
      m_impl->running = false;
      m_impl->closeProcessHandles();
      m_impl->closeJob();
      return;
    }

    m_impl->closeProcessHandles();
    m_impl->closeJob();

    m_impl->running = false;
    m_impl->result = static_cast<int>(exitCode);

#else

    int         status = 0;
    const pid_t waitResult = waitpid(m_impl->processId, &status, WNOHANG);

    if (waitResult == 0) {
      return;
    }

    if (waitResult < 0) {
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
    m_impl->recordStatus(status);

#endif
  }

  bool Process::isRunning() const {
    return m_impl && m_impl->running;
  }

  std::optional<int> Process::exitCode() const {
    return m_impl ? m_impl->result : std::nullopt;
  }

}
