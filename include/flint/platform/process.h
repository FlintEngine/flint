// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/core/api.h"

#include <chrono>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace Flint {

  enum class ProcessCompletion {
    /// Completes when the root process exits. On Windows, remaining
    /// processes in the associated job are terminated on completion.
    RootProcess,

    /// Completes only after the root process and all tracked descendants exit.
    ProcessTree
  };

  struct ProcessCommand {
      std::filesystem::path    executable;
      std::vector<std::string> arguments;
      std::filesystem::path    workingDirectory;

      ProcessCompletion completion = ProcessCompletion::ProcessTree;
  };

  class Process {
    public:
      FLINT_API Process();
      FLINT_API ~Process();

      Process(const Process &) = delete;
      Process &operator=(const Process &) = delete;

      FLINT_API          Process(Process &&) noexcept;
      FLINT_API Process &operator=(Process &&) noexcept;

      FLINT_API bool start(const std::filesystem::path    &executable,
                           const std::vector<std::string> &arguments,
                           const std::filesystem::path    &workingDirectory = {});
      FLINT_API bool start(const ProcessCommand &command);
      FLINT_API void update();

      [[nodiscard]] FLINT_API bool isRunning() const;
      [[nodiscard]] FLINT_API std::optional<int> exitCode() const;

      FLINT_API void terminate(std::chrono::milliseconds timeout = std::chrono::milliseconds(2000));

    private:
      struct Impl;
      std::unique_ptr<Impl> m_impl;
  };

}
