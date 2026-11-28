// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "source-build-watcher.h"

#include "flint/core/log.h"

#include <algorithm>
#include <array>
#include <string_view>
#include <unordered_set>
#include <utility>

namespace Flint::Internal {
  namespace {
    std::filesystem::path normalizePath(std::filesystem::path path) {
      path = path.lexically_normal();

      while (!path.empty() && path.filename().empty()) {
        const auto parent = path.parent_path();

        if (parent == path) {
          break;
        }

        path = parent;
      }

      return path;
    }
  }

  SourceBuildWatcher::SourceBuildWatcher(std::vector<std::filesystem::path> watchDirectories,
                                         std::vector<std::filesystem::path> excludePaths,
                                         ProcessCommand                     buildCommand)
    : m_watchDirectories(std::move(watchDirectories)),
      m_excludePaths(std::move(excludePaths)),
      m_buildCommand(std::move(buildCommand)) {
    if (m_buildCommand.workingDirectory.empty()) {
      m_buildCommand.workingDirectory = std::filesystem::current_path();
    } else if (m_buildCommand.workingDirectory.is_relative()) {
      m_buildCommand.workingDirectory = std::filesystem::absolute(m_buildCommand.workingDirectory);
    }

    m_buildCommand.workingDirectory = normalizePath(m_buildCommand.workingDirectory);
    for (auto &directory : m_watchDirectories) {
      if (directory.is_relative()) {
        directory = m_buildCommand.workingDirectory / directory;
      }

      directory = normalizePath(directory);

      FLINT_ENGINE_DEBUG("Resolved code hot reload watch directory '{}'", directory.string());

      if (!std::filesystem::exists(directory)) {
        FLINT_ENGINE_WARN("Code hot reload watch directory does not exist: '{}'",
                          directory.string());
      }
    }

    for (auto &excludePath : m_excludePaths) {
      if (excludePath.is_relative()) {
        excludePath = m_buildCommand.workingDirectory / excludePath;
      }
      excludePath = normalizePath(excludePath);

      FLINT_ENGINE_DEBUG("Resolved code hot reload exclude path '{}'", excludePath.string());
    }

    FLINT_ENGINE_DEBUG("Code hot reload build working directory '{}'",
                       m_buildCommand.workingDirectory.string());
  }

  void SourceBuildWatcher::update() {
    const auto now = std::chrono::steady_clock::now();

    m_process.update();

    if (now >= m_nextScan) {
      m_nextScan = now + SOURCE_SCAN_INTERVAL;

      if (hasSourceChanged()) {
        m_buildLaunchFailed = false;

        if (m_process.isRunning()) {
          m_dirty = true;
        } else {
          m_changePending = true;
          m_nextBuildAttempt = now + BUILD_DEBOUNCE;
        }
      }
    }

    if (m_process.isRunning()) {
      return;
    }

    if (m_dirty) {
      m_dirty = false;
      m_changePending = true;
      m_nextBuildAttempt = now + BUILD_DEBOUNCE;
      return;
    }

    if (m_changePending && now >= m_nextBuildAttempt) {
      if (startBuild()) {
        m_changePending = false;
      } else {
        m_nextBuildAttempt = now + BUILD_RETRY_DELAY;
      }
    }
  }

  BUILD_STATUS SourceBuildWatcher::getStatus() const {
    if (m_process.isRunning() || m_dirty) {
      return BUILD_STATUS::Building;
    }

    if (m_buildLaunchFailed) {
      return BUILD_STATUS::Failed;
    }

    if (m_changePending) {
      return BUILD_STATUS::Building;
    }

    const auto exitCode = m_process.exitCode();

    if (!exitCode.has_value()) {
      return BUILD_STATUS::Idle;
    }

    return *exitCode == 0 ? BUILD_STATUS::Succeeded : BUILD_STATUS::Failed;
  }

  bool SourceBuildWatcher::isExcluded(const std::filesystem::path &path) const {
    const auto normalizedPath = normalizePath(path);

    for (const auto &excludePath : m_excludePaths) {
      auto pathIterator = normalizedPath.begin();
      auto excludeIterator = excludePath.begin();

      for (; pathIterator != normalizedPath.end() && excludeIterator != excludePath.end();
           ++pathIterator, ++excludeIterator) {
        if (*pathIterator != *excludeIterator) {
          break;
        }
      }

      if (excludeIterator == excludePath.end()) {
        return true;
      }
    }

    return false;
  }

  bool SourceBuildWatcher::hasSourceChanged() {
    static constexpr std::array<std::string_view, 6> SOURCE_EXTENSIONS{
        ".cpp", ".cc", ".cxx", ".h", ".hpp", ".inl",
    };

    std::unordered_set<std::filesystem::path> currentFiles;
    bool                                      changed = false;

    std::error_code error;

    for (const auto &sourceDirectory : m_watchDirectories) {
      if (!std::filesystem::exists(sourceDirectory, error)) {
        error.clear();
        continue;
      }

      for (std::filesystem::recursive_directory_iterator iterator{
               sourceDirectory, std::filesystem::directory_options::skip_permission_denied, error};
           iterator != std::filesystem::recursive_directory_iterator{}; iterator.increment(error)) {
        if (error) {
          error.clear();
          continue;
        }

        if (iterator->is_directory(error) && isExcluded(iterator->path())) {
          iterator.disable_recursion_pending();
          continue;
        }

        if (!iterator->is_regular_file(error)) {
          error.clear();
          continue;
        }

        const auto &path = iterator->path();

        if (isExcluded(path)) {
          continue;
        }

        const bool isSource = std::ranges::find(SOURCE_EXTENSIONS, path.extension().string()) !=
                              SOURCE_EXTENSIONS.end();

        if (!isSource) {
          continue;
        }

        currentFiles.insert(path);

        const auto writeTime = std::filesystem::last_write_time(path, error);

        if (error) {
          error.clear();
          continue;
        }

        const auto existing = m_writeTimes.find(path);

        if (existing == m_writeTimes.end()) {
          m_writeTimes.emplace(path, writeTime);

          if (!m_initialScan) {
            changed = true;
          }

          continue;
        }

        if (existing->second != writeTime) {
          existing->second = writeTime;
          changed = true;
        }
      }
    }

    for (auto iterator = m_writeTimes.begin(); iterator != m_writeTimes.end();) {
      if (!currentFiles.contains(iterator->first)) {
        iterator = m_writeTimes.erase(iterator);

        if (!m_initialScan) {
          changed = true;
        }
      } else {
        ++iterator;
      }
    }

    m_initialScan = false;

    return changed;
  }

  bool SourceBuildWatcher::startBuild() {
    const bool alreadyFailed = m_buildLaunchFailed;

    if (!m_process.start(m_buildCommand)) {
      m_buildLaunchFailed = true;

      if (!alreadyFailed) {
        FLINT_ENGINE_ERROR("Code hot reload: failed to start game module build");
      }
      return false;
    }

    m_buildLaunchFailed = false;

    FLINT_ENGINE_INFO("Game source changed, rebuilding module");
    return true;
  }
}
