#pragma once
#include "config.h"
#include "flint/audio/audio.h"
#include "flint/core/asset-loader.h"
#include "flint/core/state.h"
#include "flint/ui/rendering/ui-renderer.h"
#include "flint/ui/ui-system.h"
#include "flint/window/IWindow.h"

#include <memory>
#include <string>

namespace Flint {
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
       * @param assetLoader Asset loader used by th render and games states.
       */
      Application(const FlintConfig &config, IAssetLoader &assetLoader);
      virtual ~Application();
      void run();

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
      UIRenderer &getUIRenderer() {
        return *m_uiRenderer;
      }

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
        return m_assetLoader;
      }

      const FlintConfig &getConfig() const {
        return m_config;
      }

      float getDisplayScale() const {
        return m_displayScale;
      }

      virtual void close();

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
       * Override to perform additional one-time setup before the first frame.
       */
      virtual void onInit() {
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

      FlintConfig                  m_config;
      GRAPHICS_BACKEND             m_backend;
      IAssetLoader                &m_assetLoader;
      std::unique_ptr<IWindow>     m_window;
      Audio                        m_audioEngine;
      std::unique_ptr<GPURenderer> m_gpuRenderer;
      UISystem                     m_uiSystem;
      std::unique_ptr<UIRenderer>  m_uiRenderer;
      StateManager                 m_stateManager;
      bool                         m_minimized = false;
      float                        m_displayScale = 1.0f;
  };
}