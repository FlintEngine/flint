// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/audio/audio.h"
#include "flint/core/api.h"
#include "flint/core/asset-loader.h"
#include "flint/core/config.h"
#include "flint/core/state.h"
#include "flint/resource/assets-manager.h"
#include "flint/ui/ui-canvas.h"
#include "flint/ui/ui-system.h"
#include "flint/window/IWindow.h"

#include <memory>
#include <string>

namespace Flint {
  namespace Internal {
    class CodeHotReloadHost;
  }

  class GPURenderer;

  /**
   * @class Application
   * @brief Entry-point base class for a Flint application.
   *
   * Owns and manages the engine's runtime systems, including the window,
   * renderer, audio engine, asset manager, UI system, and state manager.
   *
   * Provides lifecycle hooks for application-specific initialization,
   * per-frame updates, and shutdown.
   *
   * @see FlintConfig
   * @see StateManager
   * @see CodeHotReloadConfig
   */
  class Application {
    public:
      /**
       * @brief Construct and initialize a Flint application.
       *
       * Create and initialize application systems (window GPU renderer, Audio engine, and input
       * manager)
       *
       * @param config Configurations
       * @param assetLoader Asset loader used by the render and games states.
       */
      FLINT_API Application(const FlintConfig &config, IAssetLoader *assetLoader = nullptr);

      FLINT_API Application(const FlintConfig &config, IAssetLoader &assetLoader)
        : Application(config, &assetLoader) {
      }

      virtual FLINT_API ~Application();

      /**
       * @brief Execute the application lifecycle and main loop.
       *
       * Invokes onInit(), initializes code hot reloading if enabled and supported,
       * and installs the initial state before entering the main loop.
       *
       * Processes input, state transitions, application updates, hot reloading,
       * state updates, and rendering until the application exits.
       *
       * Invokes onShutdown() before shutting down code hot reloading.
       */
      FLINT_API void run();

      /** @brief returns A window reference. **/
      IWindow &getWindow() {
        return *m_window;
      }

      /** @brief returns A reference to the GPU renderer. **/
      GPURenderer &getRenderer() const {
        return *m_gpuRenderer;
      }

      /** @brief Returns the UI system. **/
      UISystem &getUISystem() {
        return m_uiSystem;
      }

      /** @brief Returns the UI renderer. **/
      UICanvas &getUICanvas() {
        return *m_uiCanvas;
      }

      FLINT_API std::string loadUIContent(const std::string &filePath);

      /** @brief returns A reference to the state manager. **/
      StateManager &getStateManager() {
        return m_stateManager;
      }

      /** @brief returns A reference to the audio engine. **/
      Audio &getAudioEngine() {
        return m_audioEngine;
      }

      /** @brief returns A reference to the asset loader **/
      IAssetLoader &getAssetLoader() {
        return *m_assetLoader;
      }

      AssetManager &getAssetManager() {
        return *m_assetManager;
      }

      const AssetManager &getAssetManager() const {
        return *m_assetManager;
      }

      const FlintConfig &getConfig() const {
        return m_config;
      }

      virtual FLINT_API void close();

    protected:
      /**
       * @brief Factory method that creates the initial game state.
       *
       * Called during run() after onInit() and code hot reload initialization,
       * before the main loop begins.
       *
       * @return Owning pointer to the initial State.
       */
      virtual std::unique_ptr<State> createInitialState() = 0;

      /**
       * @brief Optional hook called after engine systems are initialized.
       *
       * Override to perform additional one-time setup before code hot reload
       * initialization and initial state creation.
       */
      virtual void onInit() {
      }

      /**
       * @brief Optional hook for per-frame application updates.
       *
       * Called after pending state transitions are applied and before code
       * hot reload processing and state simulation updates.
       *
       * @param deltaTime Time elapsed since the previous frame, in seconds,
       * clamped to a maximum of 0.25 seconds.
       */
      virtual void onUpdate(float deltaTime) {
        (void)deltaTime;
      }

      /**
       * @brief Optional hook called after the main loop exits.
       *
       * Override to release application-specific resources that depend on
       * engine systems or loaded game module generations.
       *
       * @note Called before code hot reload shutdown and module unloading.
       */
      virtual void onShutdown() {
      }

    private:
      void init();
      void setupGlobalEvents();
      void updateDisplayScale();

      void initializeCodeHotReload();
      void updateCodeHotReload();
      void shutdownCodeHotReload();

      SDL_GPUPresentMode getPresentMode(GRAPHICS_PRESENT_MODE presentMode);

      FlintConfig                   m_config;
      GRAPHICS_BACKEND              m_backend;
      std::unique_ptr<IAssetLoader> m_ownedAssetLoader;
      IAssetLoader                 *m_assetLoader;
      std::unique_ptr<IWindow>      m_window;
      Audio                         m_audioEngine;
      std::unique_ptr<GPURenderer>  m_gpuRenderer;
      std::unique_ptr<AssetManager> m_assetManager;
      UISystem                      m_uiSystem;
      std::unique_ptr<UICanvas>     m_uiCanvas;
      StateManager                  m_stateManager;
      bool                          m_minimized = false;

      std::unique_ptr<Internal::CodeHotReloadHost> m_codeHotReloadHost;
  };
}
