// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/core/game-module-loader.h"
#include "flint/core/game-module.h"

#include <cstddef>
#include <memory>

namespace Flint {

  class Application;
  class StateManager;

  class CodeHotReloadHost {
    public:
      CodeHotReloadHost() = default;
      ~CodeHotReloadHost();

      CodeHotReloadHost(const CodeHotReloadHost &) = delete;
      CodeHotReloadHost &operator=(const CodeHotReloadHost &) = delete;

      bool initialize(Application &application, StateManager &stateManager);
      void update(float deltaTime);
      void shutdown();

    private:
      using GetGameModuleFn = const GameModule *(*)();

      Application  *m_application = nullptr;
      StateManager *m_stateManager = nullptr;

      std::unique_ptr<GameModuleLoader> m_loader;

      GetGameModuleFn   m_getGameModule = nullptr;
      const GameModule *m_gameModule = nullptr;
  };

}
