// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "state-ops.h"

#include <cstddef>
#include <cstdint>

namespace Flint {
  constexpr std::uint32_t GAME_MODULE_ABI_VERSION = 3;

  struct GameModuleState {
      void       *data = nullptr;
      std::size_t size = 0;
  };

  struct GameModuleContext {
      void         *hostData = nullptr;
      void         *runtimeData = nullptr;
      std::size_t   runtimeDataSize = 0;
      std::uint32_t runtimeDataVersion = 0;
  };

  struct GameModule {
      std::uint32_t abiVersion;

      const StateOps *stateOps;
      std::size_t     stateOpsCount;

      std::size_t stateSize;
      std::size_t stateAlignment;

      void (*constructState)(GameModuleState &);
      void (*destroyState)(GameModuleState &);

      void (*initialize)(GameModuleContext &, GameModuleState &);
      void (*update)(GameModuleContext &, GameModuleState &, float deltaTime);
      void (*shutdown)(GameModuleContext &, GameModuleState &);
  };
}
