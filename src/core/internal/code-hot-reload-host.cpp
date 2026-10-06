// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/core/internal/code-hot-reload-host.h"

#include "flint/core/application.h"
#include "flint/core/log.h"
#include "flint/core/state.h"

#include <filesystem>
#include <new>

#ifdef _WIN32
  #include <Windows.h>
#endif

namespace {

#ifdef _WIN32
  std::filesystem::path getExecutableDirectory() {
    wchar_t path[MAX_PATH];

    const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);

    if (length == 0) {
      return {};
    }

    return std::filesystem::path(path).parent_path();
  }
#endif

}

namespace Flint {

  CodeHotReloadHost::~CodeHotReloadHost() {
    shutdown();
  }

  bool CodeHotReloadHost::initialize(Application &application, StateManager &stateManager) {
#ifdef _WIN32
    const auto executableDirectory = getExecutableDirectory();

    if (executableDirectory.empty()) {
      FLINT_ENGINE_ERROR("Code hot reload: failed to determine executable directory");
      return false;
    }

    const auto modulePath = executableDirectory /
                            (application.getConfig().app.appName + "Module.dll");

    m_loader = std::make_unique<GameModuleLoader>(modulePath);

    if (!m_loader->load()) {
      FLINT_ENGINE_ERROR("Code hot reload: failed to load game module");
      return false;
    }

    m_getGameModule = m_loader->getSymbol<GetGameModuleFn>("flintGetGameModule");

    if (!m_getGameModule) {
      FLINT_ENGINE_ERROR("Code hot reload: failed to find flintGetGameModule");
      return false;
    }

    m_gameModule = m_getGameModule();

    if (!m_gameModule) {
      FLINT_ENGINE_ERROR("Code hot reload: flintGetGameModule returned null");
      return false;
    }

    if (m_gameModule->abiVersion != GAME_MODULE_ABI_VERSION) {
      FLINT_ENGINE_ERROR("Code hot reload: ABI mismatch: expected {}, got {}",
                         GAME_MODULE_ABI_VERSION, m_gameModule->abiVersion);

      return false;
    }

    if (m_gameModule->stateOpsCount > 0 && !m_gameModule->stateOps) {
      FLINT_ENGINE_ERROR("Code hot reload: state operations are missing");
      return false;
    }

    if (!stateManager.canInstallStateOps(m_gameModule->stateOps, m_gameModule->stateOpsCount)) {
      FLINT_ENGINE_ERROR("Code hot reload: initial state operations are incompatible");

      return false;
    }

    stateManager.installStateOps(m_gameModule->stateOps, m_gameModule->stateOpsCount);

    m_application = &application;
    m_stateManager = &stateManager;

    FLINT_ENGINE_INFO("Code hot reload initialized");
    FLINT_ENGINE_DEBUG("Watching game module '{}'", modulePath.string());

    return true;
#else
    (void)application;
    (void)stateManager;

    return false;
#endif
  }

  void CodeHotReloadHost::update(float deltaTime) {
    if (!m_loader || !m_gameModule || !m_stateManager) {
      return;
    }

    switch (m_loader->update()) {
      case MODULE_UPDATE_RESULT::ReloadRequired:
        {
          if (!m_loader->prepareReload()) {
            break;
          }

          const auto pendingGetGameModule = m_loader->getPendingSymbol<GetGameModuleFn>(
              "flintGetGameModule");

          if (!pendingGetGameModule) {
            FLINT_ENGINE_ERROR("Code hot reload rejected: "
                               "flintGetGameModule is missing");

            m_loader->rejectReload();
            break;
          }

          const GameModule *newGameModule = pendingGetGameModule();

          if (!newGameModule) {
            FLINT_ENGINE_ERROR("Code hot reload rejected: "
                               "flintGetGameModule returned null");

            m_loader->rejectReload();
            break;
          }

          if (newGameModule->abiVersion != GAME_MODULE_ABI_VERSION) {
            FLINT_ENGINE_ERROR("Code hot reload rejected: "
                               "ABI version changed from {} to {}",
                               GAME_MODULE_ABI_VERSION, newGameModule->abiVersion);

            m_loader->rejectReload();
            break;
          }

          if (newGameModule->stateOpsCount > 0 && !newGameModule->stateOps) {
            FLINT_ENGINE_ERROR("Code hot reload rejected: "
                               "state operations are missing");

            m_loader->rejectReload();
            break;
          }

          if (!m_stateManager->canInstallStateOps(newGameModule->stateOps,
                                                  newGameModule->stateOpsCount)) {
            FLINT_ENGINE_ERROR("Code hot reload rejected: "
                               "game state layout changed");

            m_loader->rejectReload();
            break;
          }

          m_loader->commitReload();

          m_getGameModule = pendingGetGameModule;
          m_gameModule = newGameModule;

          m_stateManager->installStateOps(m_gameModule->stateOps, m_gameModule->stateOpsCount);

          FLINT_ENGINE_INFO("Code hot reload completed");

          break;
        }

      case MODULE_UPDATE_RESULT::Failed:
        FLINT_ENGINE_ERROR("Failed to check game module for changes");
        break;

      case MODULE_UPDATE_RESULT::NoChange:
        break;
    }
  }

  void CodeHotReloadHost::shutdown() {
    if (m_stateManager) {
      m_stateManager->clearStates();
    }

    m_gameModule = nullptr;
    m_getGameModule = nullptr;

    m_application = nullptr;
    m_stateManager = nullptr;

    if (m_loader) {
      m_loader->unload();
      m_loader.reset();
    }
  }

}
