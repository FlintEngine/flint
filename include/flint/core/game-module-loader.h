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

  /**
   * @brief Result of checking the game module for changes.
   */
  enum class MODULE_UPDATE_RESULT {
    NoChange,      /**< No reload currently required. */
    ReloadRequired /**< A pending module generation is ready for preparation. */
  };

  /**
   * @class GameModuleLoader
   * @brief Manages the loading and reloading of game module generations.
   *
   * Loads modules through shadow copies, allowing the original module file
   * to be rebuilt while the current generation remains loaded.
   *
   * Reloading follows a staged lifecycle:
   * 1. update() detects changes to the original module.
   * 2. prepareReload() loads a pending generation.
   * 3. The caller validates the pending module.
   * 4. commitReload() or rejectReload() finalizes the reload.
   *
   * Previous generations are retained until unload() or destruction to
   * preserve access to code referenced by existing state instances.
   *
   * @note This class manages module lifetime and symbol resolution.
   * ABI and state compatibility validation are the caller's responsibility.
   *
   * @see DynamicLibrary
   * @see GameModule
   * @see StateManager
   */
  class GameModuleLoader {
    public:
      /**
       * @brief Construct a loader for a game module.
       *
       * @param modulePath Path to the original game module library.
       */
      explicit GameModuleLoader(std::filesystem::path modulePath);

      ~GameModuleLoader();

      GameModuleLoader(const GameModuleLoader &) = delete;
      GameModuleLoader &operator=(const GameModuleLoader &) = delete;

      /**
       * @brief Load the initial game module generation.
       *
       * Creates and loads a shadow copy of the original module.
       * If a generation is already loaded, no additional loading occurs.
       *
       * @return true if a module is loaded, false otherwise.
       */
      bool load();

      /**
       * @brief Prepare a pending game module generation for validation.
       *
       * Creates and loads a shadow copy without replacing the active module.
       * The pending module's symbols can be resolved through getPendingSymbol().
       *
       * @return true if the pending generation is loaded, false otherwise.
       *
       * @note Temporary loading failures may be retried when update()
       * returns MODULE_UPDATE_RESULT::ReloadRequired.
       *
       * @see commitReload()
       * @see rejectReload()
       */
      bool prepareReload();

      /**
       * @brief Promote the pending generation to the active game module.
       *
       * Retains the previously active generation and its shadow copy.
       * Does nothing if no pending generation is loaded.
       *
       * @pre The caller must validate the pending module before committing.
       *
       * @warning Does not perform ABI or state compatibility validation.
       */
      void commitReload();

      /**
       * @brief Discard the pending game module generation.
       *
       * Releases the pending library and attempts to remove its shadow copy
       * without modifying the active generation.
       *
       * The rejected module revision is not retried until another change
       * to the original module is detected.
       */
      void rejectReload();

      /**
       * @brief Resolve an exported symbol from the pending generation.
       *
       * @tparam T Pointer type corresponding to the exported symbol.
       * @param name Name of the exported symbol.
       * @return Symbol pointer, or nullptr if the symbol cannot be resolved
       * or no pending generation is loaded.
       *
       * @warning Resolved symbols must not be used after their owning
       * generation has been unloaded.
       *
       * @see DynamicLibrary::getSymbol()
       */
      template <typename T>
      T getPendingSymbol(const char *name) const {
        if (!m_pendingLibrary.isLoaded()) {
          return nullptr;
        }

        return m_pendingLibrary.getSymbol<T>(name);
      }

      /**
       * @brief Check the original game module for changes.
       *
       * Tracks the module's last modification time and determines when
       * a pending generation is ready for a preparation attempt.
       *
       * @return MODULE_UPDATE_RESULT::ReloadRequired if a reload should
       * be attempted, otherwise MODULE_UPDATE_RESULT::NoChange.
       *
       * @note Does not load or commit a replacement generation.
       */
      MODULE_UPDATE_RESULT update();

      /**
       * @brief Unload all managed game module generations.
       *
       * Releases active, pending, and retired libraries and attempts to
       * remove their associated shadow copies.
       *
       * @warning All objects requiring code from managed generations must be
       * destroyed before unloading. Callbacks referencing these generations
       * must no longer be invoked.
       */
      void unload();

      /**
       * @brief Resolve an exported symbol from the active generation.
       *
       * @tparam T Pointer type corresponding to the exported symbol.
       * @param name Name of the exported symbol.
       * @return Symbol pointer, or nullptr if the symbol cannot be resolved
       * or no active generation is loaded.
       *
       * @warning Resolved symbols must not be used after their owning
       * generation has been unloaded.
       *
       * @see DynamicLibrary::getSymbol()
       */
      template <typename T>
      T getSymbol(const char *name) const {
        if (!m_library.isLoaded()) {
          return nullptr;
        }

        return m_library.getSymbol<T>(name);
      }

      /** @brief Return whether an active game module generation is loaded. */
      [[nodiscard]] bool isLoaded() const {
        return m_library.isLoaded();
      }

      /** @brief Return the original game module path, not its shadow copy. */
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
