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
   * @brief Entry-point base class for a Flint application.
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
       * @brief Factory method that creates the game state pushed into the stack.
       *
       * Called once in during run() before the main loop begins.
       *
       * @return Owning pointer to the initial State.
       */
      virtual std::unique_ptr<State> createInitialState() = 0;

      /**
       * @brief Optional hook called after engine is fully initialized.
       *
       * Override to perform an additional one-time setup before the first frame.
       */
      virtual void onInit() {
      }

      virtual void onUpdate(float deltaTime) {
        (void)deltaTime;
      }

      /**
       * @brief Optional hook called just before the engine shuts down.
       *
       * Override to release resources that depend on the engine still being alive.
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
