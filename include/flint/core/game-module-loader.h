// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/platform/dynamic-library.h"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <vector>

namespace Flint {

  enum class MODULE_UPDATE_RESULT {
    NoChange,
    ReloadRequired
  };

  class GameModuleLoader {
    public:
      explicit GameModuleLoader(std::filesystem::path modulePath);
      ~GameModuleLoader();

      GameModuleLoader(const GameModuleLoader &) = delete;
      GameModuleLoader &operator=(const GameModuleLoader &) = delete;

      bool load();

      bool prepareReload();
      void commitReload();
      void rejectReload();

      template <typename T>
      T getPendingSymbol(const char *name) const {
        if (!m_pendingLibrary.isLoaded()) {
          return nullptr;
        }

        return m_pendingLibrary.getSymbol<T>(name);
      }

      MODULE_UPDATE_RESULT update();

      void unload();

      template <typename T>
      T getSymbol(const char *name) const {
        if (!m_library.isLoaded()) {
          return nullptr;
        }

        return m_library.getSymbol<T>(name);
      }

      [[nodiscard]] bool isLoaded() const {
        return m_library.isLoaded();
      }

      [[nodiscard]] const std::filesystem::path &getModulePath() const {
        return m_modulePath;
      }

    private:
      struct RetiredGeneration {
          DynamicLibrary        library;
          std::filesystem::path shadowPath;
      };

      bool loadGeneration(std::filesystem::file_time_type writeTime);

      void beginPendingReload(std::filesystem::file_time_type writeTime);

      void clearPendingReload();

      std::uint64_t getProcessId();

      [[nodiscard]] std::filesystem::path createShadowPath();

      DynamicLibrary        m_library;
      std::filesystem::path m_modulePath;
      std::filesystem::path m_shadowPath;

      DynamicLibrary                  m_pendingLibrary;
      std::filesystem::path           m_pendingShadowPath;
      std::filesystem::file_time_type m_pendingLibraryWriteTime{};

      std::filesystem::file_time_type m_lastWriteTime{};
      std::uint32_t                   m_generation = 0;

      std::optional<std::filesystem::file_time_type> m_pendingWriteTime;

      std::chrono::steady_clock::time_point m_nextPrepareAttempt{};

      bool m_prepareFailureLogged = false;
      bool m_inspectionFailureLogged = false;

      std::vector<RetiredGeneration> m_retiredGenerations;
  };

}
