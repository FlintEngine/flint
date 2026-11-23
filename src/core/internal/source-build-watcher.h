// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once
#include "flint/core/api.h"
#include "flint/platform/process.h"

#include <chrono>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

namespace Flint::Internal {

  enum class BUILD_STATUS {
    Idle,
    Building,
    Succeeded,
    Failed
  };

  class SourceBuildWatcher {
    public:
      FLINT_TEST_API SourceBuildWatcher(std::vector<std::filesystem::path> watchDirectories,
                                        std::vector<std::filesystem::path> excludePaths,
                                        ProcessCommand                     buildCommand);

      FLINT_TEST_API void update();

      [[nodiscard]] FLINT_TEST_API BUILD_STATUS getStatus() const;
      [[nodiscard]] FLINT_TEST_API bool         isExcluded(const std::filesystem::path &path) const;

    private:
      bool hasSourceChanged();
      bool startBuild();

      bool m_initialScan = true;

      std::vector<std::filesystem::path> m_watchDirectories;
      std::vector<std::filesystem::path> m_excludePaths;
      ProcessCommand                     m_buildCommand;

      std::unordered_map<std::filesystem::path, std::filesystem::file_time_type> m_writeTimes;

      Process m_process;

      bool m_dirty = false;
      bool m_changePending = false;
      bool m_buildLaunchFailed = false;

      std::chrono::steady_clock::time_point m_nextScan{};
      std::chrono::steady_clock::time_point m_nextBuildAttempt{};

      static constexpr auto SOURCE_SCAN_INTERVAL = std::chrono::milliseconds(100);
      static constexpr auto BUILD_DEBOUNCE = std::chrono::milliseconds(200);
      static constexpr auto BUILD_RETRY_DELAY = std::chrono::seconds(1);
  };
}
