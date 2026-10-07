// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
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
  const GameModule *getGameModuleDefinition() {
    struct ModuleStorage {
        std::array<StateOps, sizeof...(States)> stateOperations{makeStateOps<States>()...};

        GameModule module{
            .abiVersion = GAME_MODULE_ABI_VERSION,
            .stateOps = stateOperations.data(),
            .stateOpsCount = stateOperations.size(),
        };
    };

    static const ModuleStorage storage{};

    return &storage.module;
  }

}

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
    return ::Flint::getGameModuleDefinition<__VA_ARGS__>();                                        \
  }                                                                                                \
  }
