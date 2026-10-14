// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include <chrono>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace Flint {

  struct ProcessCommand {
      std::filesystem::path    executable;
      std::vector<std::string> arguments;
      std::filesystem::path    workingDirectory;
  };

  class Process {
    public:
      Process();
      ~Process();

      Process(const Process &) = delete;
      Process &operator=(const Process &) = delete;

      Process(Process &&) noexcept;
      Process &operator=(Process &&) noexcept;

      bool start(const std::filesystem::path &executable, const std::vector<std::string> &arguments,
                 const std::filesystem::path &workingDirectory = {});
      bool start(const ProcessCommand &command);
      void update();

      [[nodiscard]] bool               isRunning() const;
      [[nodiscard]] std::optional<int> exitCode() const;

      void terminate(std::chrono::milliseconds timeout = std::chrono::milliseconds(2000));

    private:
      struct Impl;
      std::unique_ptr<Impl> m_impl;
  };

}
