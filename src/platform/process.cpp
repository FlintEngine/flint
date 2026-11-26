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

      [[nodiscard]] std::optional<bool> jobHasActiveProcesses() const {
        if (!job) {
          return false;
        }

        JOBOBJECT_BASIC_ACCOUNTING_INFORMATION accounting{};

        if (!QueryInformationJobObject(job, JobObjectBasicAccountingInformation, &accounting,
                                       sizeof(accounting), nullptr)) {
          return std::nullopt;
        }

        return accounting.ActiveProcesses > 0;
      }

      void closeJob() {
        if (job) {
          CloseHandle(job);
          job = nullptr;
        }
      }
#else
      pid_t processId = -1;
      pid_t processGroupId = -1;

      void recordStatus(int status) {
        if (WIFEXITED(status)) {
          result = WEXITSTATUS(status);
        } else if (WIFSIGNALED(status)) {
          result = 128 + WTERMSIG(status);
        } else {
          result = -1;
        }
      }

      [[nodiscard]] bool processGroupExists() const {
        if (processGroupId <= 0) {
          return false;
        }

        if (kill(-processGroupId, 0) == 0) {
          return true;
        }

        return errno == EPERM;
      }

      bool reapChild() {
        if (processId <= 0) {
          return true;
        }

        int status = 0;

        while (true) {
          const pid_t reaped = waitpid(processId, &status, WNOHANG);

          if (reaped == processId) {
            recordStatus(status);
            processId = -1;
            return true;
          }

          if (reaped == 0) {
            return false;
          }

          if (errno == EINTR) {
            continue;
          }

          if (!result) {
            result = -1;
          }

          processId = -1;
          return true;
        }
      }
#endif

      bool               running = false;
      std::optional<int> result;
      ProcessCompletion  completion = ProcessCompletion::ProcessTree;

      ~Impl() {
        terminate(std::chrono::milliseconds(2000));

#ifdef _WIN32
        closeProcessHandles();
        closeJob();
#endif
      }

      void terminate(std::chrono::milliseconds timeout) {
#ifdef _WIN32
        if (!running) {
          return;
        }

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

        running = false;
#else
        if (!running && processId <= 0 && processGroupId <= 0) {
          return;
        }
        const auto waitForShutdown = [&](std::chrono::milliseconds limit) {
          const auto deadline = std::chrono::steady_clock::now() + limit;

          do {
            reapChild();

            const bool childGone = processId <= 0;
            const bool groupGone = !processGroupExists();

            if (childGone && groupGone) {
              processGroupId = -1;
              return true;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(10));
          } while (std::chrono::steady_clock::now() < deadline);

          return false;
        };

        if (processGroupId > 0 && processGroupExists()) {
          kill(-processGroupId, SIGTERM);
        } else if (processId > 0) {
          kill(processId, SIGTERM);
        }

        if (!waitForShutdown(timeout)) {
          if (processGroupId > 0 && processGroupExists()) {
            kill(-processGroupId, SIGKILL);
          } else if (processId > 0) {
            kill(processId, SIGKILL);
          }

          waitForShutdown(std::chrono::milliseconds(500));
        }

        reapChild();

        processId = -1;
        processGroupId = -1;
        running = false;
#endif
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
    return start({
        .executable = executable,
        .arguments = arguments,
        .workingDirectory = workingDirectory,
    });
  }

  bool Process::start(const ProcessCommand &command) {
    if (!m_impl || m_impl->running || command.executable.empty()) {
      return false;
    }

    m_impl->result.reset();

#ifdef _WIN32

    std::wstring commandLine = Internal::escapeWindowsArgument(command.executable.wstring());

    for (const auto &argument : command.arguments) {
      commandLine += L" ";
      commandLine += Internal::escapeWindowsArgument(std::filesystem::path(argument).wstring());
    }

    STARTUPINFOW startupInfo{};
    startupInfo.cb = sizeof(startupInfo);

    PROCESS_INFORMATION processInfo{};

    const std::wstring workingDirectoryString = command.workingDirectory.empty()
                                                    ? std::wstring{}
                                                    : command.workingDirectory.wstring();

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
        nullptr, commandLine.data(), nullptr, nullptr, FALSE, CREATE_SUSPENDED, nullptr,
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
    m_impl->completion = command.completion;
    m_impl->running = true;

    return true;

#else

    std::vector<std::string> argumentStorage;
    argumentStorage.reserve(command.arguments.size() + 1);
    argumentStorage.emplace_back(command.executable.string());

    for (const auto &argument : command.arguments) {
      argumentStorage.emplace_back(argument);
    }

    std::vector<char *> argumentPointers;
    argumentPointers.reserve(argumentStorage.size() + 1);

    for (auto &argument : argumentStorage) {
      argumentPointers.push_back(argument.data());
    }

    argumentPointers.push_back(nullptr);

    const std::string workingDirectoryString = command.workingDirectory.string();

    posix_spawn_file_actions_t actions;

    if (posix_spawn_file_actions_init(&actions) != 0) {
      return false;
    }

    if (!workingDirectoryString.empty()) {
      if (posix_spawn_file_actions_addchdir_np(&actions, workingDirectoryString.c_str()) != 0) {
        posix_spawn_file_actions_destroy(&actions);
        return false;
      }
    }

    posix_spawnattr_t attributes;

    if (posix_spawnattr_init(&attributes) != 0) {
      posix_spawn_file_actions_destroy(&actions);
      return false;
    }

    if (posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETPGROUP) != 0) {
      posix_spawnattr_destroy(&attributes);
      posix_spawn_file_actions_destroy(&actions);
      return false;
    }

    if (posix_spawnattr_setpgroup(&attributes, 0) != 0) {
      posix_spawnattr_destroy(&attributes);
      posix_spawn_file_actions_destroy(&actions);
      return false;
    }

    pid_t processId = -1;

    const int error = posix_spawnp(&processId, argumentPointers.front(), &actions, &attributes,
                                   argumentPointers.data(), environ);

    posix_spawnattr_destroy(&attributes);
    posix_spawn_file_actions_destroy(&actions);

    if (error != 0) {
      return false;
    }

    m_impl->processId = processId;
    m_impl->processGroupId = processId;
    m_impl->completion = command.completion;
    m_impl->running = true;

    return true;

#endif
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

    m_impl->result = static_cast<int>(exitCode);

    if (m_impl->completion == ProcessCompletion::RootProcess) {
      m_impl->closeProcessHandles();
      m_impl->closeJob();
      m_impl->running = false;
      return;
    }

    const auto activeProcesses = m_impl->jobHasActiveProcesses();

    if (!activeProcesses.has_value()) {
      return;
    }

    if (*activeProcesses) {
      return;
    }

    m_impl->closeProcessHandles();
    m_impl->closeJob();
    m_impl->running = false;

#else
    m_impl->reapChild();

    if (m_impl->processId > 0) {
      return;
    }

    if (m_impl->completion == ProcessCompletion::RootProcess) {
      m_impl->terminate(std::chrono::milliseconds(500));
      return;
    }

    if (m_impl->processGroupExists()) {
      return;
    }

    m_impl->processGroupId = -1;
    m_impl->running = false;

#endif
  }

  bool Process::isRunning() const {
    return m_impl && m_impl->running;
  }

  std::optional<int> Process::exitCode() const {
    return m_impl ? m_impl->result : std::nullopt;
  }
}
