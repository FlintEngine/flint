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

  constexpr std::uint32_t GAME_MODULE_ABI_VERSION = 4;

  struct GameModule {
      std::uint32_t   abiVersion;
      const StateOps *stateOps;
      std::size_t     stateOpsCount;
  };

  template <typename... States>
  struct GameModuleStorage {
      std::array<StateOps, sizeof...(States)> stateOperations{
          makeStateOps<States>()...}; /**< Owned operation table for the supplied state types. */

      GameModule module{
          .abiVersion = GAME_MODULE_ABI_VERSION,
          .stateOps = stateOperations.data(),
          .stateOpsCount = stateOperations.size(),
      };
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

#define FLINT_DEFINE_GAME_MODULE(...)                                                              \
  extern "C" {                                                                                     \
  FLINT_GAME_MODULE_EXPORT const ::Flint::GameModule *flintGetGameModule() {                       \
    static const ::Flint::GameModuleStorage<__VA_ARGS__> storage{};                                \
    return &storage.module;                                                                        \
  }                                                                                                \
  }
