// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/platform/process.h"

#include <utility>

#ifdef _WIN32
  #include <Windows.h>
#endif

namespace Flint {

  struct Process::Impl {
#ifdef _WIN32
      PROCESS_INFORMATION processInfo{};
#endif

      bool               running = false;
      std::optional<int> result;
  };

  Process::Process()
    : m_impl(std::make_unique<Impl>()) {
  }

  Process::~Process() {
#ifdef _WIN32
    if (m_impl->processInfo.hThread) {
      CloseHandle(m_impl->processInfo.hThread);
    }

    if (m_impl->processInfo.hProcess) {
      CloseHandle(m_impl->processInfo.hProcess);
    }
#endif
  }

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
    std::wstring commandLine = L"\"" + executable.wstring() + L"\"";

    for (const auto &argument : arguments) {
      commandLine += L" \"";

      const auto wideArgument = std::filesystem::path(argument).wstring();

      commandLine += wideArgument;
      commandLine += L"\"";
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
    return false;
#endif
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

    CloseHandle(m_impl->processInfo.hThread);
    CloseHandle(m_impl->processInfo.hProcess);

    m_impl->processInfo = {};
    m_impl->running = false;
    m_impl->result = static_cast<int>(exitCode);
#endif
  }

  bool Process::isRunning() const {
    return m_impl->running;
  }

  std::optional<int> Process::exitCode() const {
    return m_impl->result;
  }

}
