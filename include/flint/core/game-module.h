// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include <cstddef>
#include <cstdint>

namespace Flint {

  constexpr std::uint32_t GAME_MODULE_ABI_VERSION = 1;

  struct GameModuleState {
      void       *data = nullptr;
      std::size_t size = 0;
  };

  struct GameModuleContext {
      // pointers/references to host-owned Flint services
  };

  struct GameModule {
      std::uint32_t abiVersion;

      std::size_t stateSize;
      std::size_t stateAlignment;

      void (*constructState)(GameModuleState &);
      void (*destroyState)(GameModuleState &);

      void (*initialize)(GameModuleContext &, GameModuleState &);
      void (*update)(GameModuleContext &, GameModuleState &, float deltaTime);
      void (*shutdown)(GameModuleContext &, GameModuleState &);
  };

}
