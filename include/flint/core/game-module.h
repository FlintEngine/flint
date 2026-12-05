// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio

/**
 * @file
 * @brief Game module ABI, state operation storage, and module export macros.
 *
 * Defines the interface used by Flint to discover and validate
 * game modules during code hot reloading.
 *
 * @see Flint::GameModule
 * @see Flint::GameModuleStorage
 * @see FLINT_DEFINE_GAME_MODULE
 */

#pragma once

#include "state-ops.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace Flint {
  /**
   * @brief ABI version of the game module interface.
   *
   * Increment when introducing incompatible changes to the game module
   * contract.
   *
   * @note A matching ABI version does not guarantee compatibility
   * between individual state layouts.
   *
   * @warning The game module interface is intended for development-time
   * hot reloading and does not provide a stable binary plugin ABI.
   */
  constexpr std::uint32_t GAME_MODULE_ABI_VERSION = 4;

  /**
   * @struct GameModule
   * @brief Describes the state operations exposed by a game module.
   *
   * Provides the ABI version and operation table used by the engine
   * to validate and dispatch module-defined state behavior.
   *
   * @note The operation table is owned by the game module and remains
   *       valid only while its backing storage and library remain alive.
   */
  struct GameModule {
      std::uint32_t   abiVersion;    /**< Game module ABI version. */
      const StateOps *stateOps;      /**< Non-owning pointer to the state operation table. */
      std::size_t     stateOpsCount; /**< Number of entries in the operation table. */
  };

  /**
   * @struct GameModuleStorage
   * @brief Owns the state operation table and its game module descriptor.
   *
   * Generates a StateOps entry for each registered state type and
   * exposes the resulting table through GameModule.
   *
   * @tparam States State types registered by the game module.
   *
   * @warning The module descriptor references the internal operation
   *          table. Do not copy or move initialized storage without
   *          updating that reference.
   *
   * @see GameModule
   * @see makeStateOps
   */
  template <typename... States>
  struct GameModuleStorage {
      std::array<StateOps, sizeof...(States)> stateOperations{
          makeStateOps<States>()...}; /**< Owned operation table for the supplied state types. */

      GameModule module{
          .abiVersion = GAME_MODULE_ABI_VERSION,
          .stateOps = stateOperations.data(),
          .stateOpsCount = stateOperations.size(),
      }; /**< Game module descriptor. */
  };
}

/**
 * @def FLINT_GAME_MODULE_EXPORT
 * @brief Platform-specific symbol visibility attribute for game module exports.
 */
#ifdef _WIN32
  #define FLINT_GAME_MODULE_EXPORT __declspec(dllexport)
#elif defined(__GNUC__) || defined(__clang__)
  #define FLINT_GAME_MODULE_EXPORT __attribute__((visibility("default")))
#else
  #define FLINT_GAME_MODULE_EXPORT
#endif

/**
 * @brief Define the exported entry point for a game module.
 *
 * Generates the C-linkage flintGetGameModule() entry point and
 * registers the supplied state types in a static operation table.
 *
 * The returned GameModule descriptor remains valid for the lifetime
 * of the loaded module.
 *
 * @param ... State types exposed by the game module.
 *
 * @note Define exactly once in each game module.
 *
 * @code{.cpp}
 * FLINT_DEFINE_GAME_MODULE(MenuState, GameplayState, PauseState)
 * @endcode
 *
 * @see Flint::GameModule
 * @see Flint::GameModuleStorage
 */
#define FLINT_DEFINE_GAME_MODULE(...)                                                              \
  extern "C" {                                                                                     \
  FLINT_GAME_MODULE_EXPORT const ::Flint::GameModule *flintGetGameModule() {                       \
    static const ::Flint::GameModuleStorage<__VA_ARGS__> storage{};                                \
    return &storage.module;                                                                        \
  }                                                                                                \
  }
