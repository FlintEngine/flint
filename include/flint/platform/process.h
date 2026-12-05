// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio

/**
 * @file
 * @brief Cross-platform process management and completion policies.
 *
 * Provides facilities for launching, monitoring, and terminating
 * external processes and their tracked descendants.
 *
 * @see Flint::Process
 * @see Flint::ProcessCommand
 * @see Flint::ProcessCompletion
 */
#pragma once

#include "flint/core/api.h"

#include <chrono>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace Flint {
  /**
   * @brief Determines when a managed process is considered complete.
   */
  enum class ProcessCompletion {
    RootProcess, /**< Complete when the root process exits and terminate
                      remaining tracked descendants. */

    ProcessTree /**< Complete after the root process and all tracked
                     descendants exit. */
  };

  /**
   * @brief Configuration for launching an external process.
   */
  struct ProcessCommand {
      std::filesystem::path    executable;       /**< Executable name or path. */
      std::vector<std::string> arguments;        /**< Arguments passed to the executable. */
      std::filesystem::path    workingDirectory; /**< Initial working directory.
                                                      If empty, inherits the caller's
                                                      working directory. */

      ProcessCompletion completion =
          ProcessCompletion::ProcessTree; /**< Process completion policy. */
  };

  /**
   * @class Process
   * @brief Cross-platform external process and process-tree management.
   *
   * Owns the launched process and its associated platform resources.
   * Remaining managed processes are terminated on destruction.
   *
   * @note Call update() periodically to refresh process state and
   *       perform completion cleanup.
   *
   * @see ProcessCommand
   * @see ProcessCompletion
   */
  class Process {
    public:
      FLINT_API Process();
      FLINT_API ~Process();

      Process(const Process &) = delete;
      Process &operator=(const Process &) = delete;

      FLINT_API Process(Process &&) noexcept;

      /**
       * @brief Transfer process ownership, terminating any previously
       *        managed process.
       */
      FLINT_API Process &operator=(Process &&) noexcept;

      /**
       * @brief Start an external process.
       *
       * Uses ProcessCompletion::ProcessTree as the completion policy.
       *
       * @param executable Executable name or path.
       * @param arguments Arguments passed to the executable.
       * @param workingDirectory Initial working directory. If empty,
       * inherits the caller's working directory.
       *
       * @return true if the process was started, false otherwise.
       *
       * @see start(const ProcessCommand &)
       */
      FLINT_API bool start(const std::filesystem::path    &executable,
                           const std::vector<std::string> &arguments,
                           const std::filesystem::path    &workingDirectory = {});

      /**
       * @brief Start an external process using the supplied configuration.
       *
       * @param command Process launch configuration.
       * @return true if the process was started, false otherwise.
       *
       * @note Returns false if this instance is already managing an active process.
       */
      FLINT_API bool start(const ProcessCommand &command);

      /**
       * @brief Refresh process state and perform completion cleanup.
       *
       * @note RootProcess completion may block while remaining tracked descendants are terminated
       * on POSIX platforms.
       */
      FLINT_API void update();

      /** @brief Return the last observed process state. */
      [[nodiscard]] FLINT_API bool isRunning() const;

      /**
       * @brief Return the recorded root process exit status.
       *
       * @return Exit code, or std::nullopt if unavailable.
       *
       * @note An exit code may be available before all tracked
       * descendants have exited.
       */
      [[nodiscard]] FLINT_API std::optional<int> exitCode() const;

      /**
       * @brief Terminate the managed process and its tracked descendants.
       *
       * @param timeout Duration to wait for process termination.
       *
       * @note Additional forced termination on POSIX platforms may exceed the supplied timeout.
       */
      FLINT_API void terminate(std::chrono::milliseconds timeout = std::chrono::milliseconds(2000));

    private:
      struct Impl;
      std::unique_ptr<Impl> m_impl;
  };

}
