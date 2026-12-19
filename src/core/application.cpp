// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/core/application.h"

#include "internal/code-hot-reload-host.h"

#include "flint/fonts/noto-sans-regular.h"
#include "flint/graphics/renderer.h"
#include "flint/input/input.h"
#include "flint/resource/filesystem.h"
#include "flint/ui/ui-builder.h"
#include "flint/ui/ui-parser.h"
#include "flint/window/sdl-window.h"

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_textengine.h>
#include <SDL3_ttf/SDL_ttf.h>

namespace Flint {

  Application::Application(const FlintConfig &config, IAssetLoader *assetLoader)
    : m_config(config),
      m_ownedAssetLoader(assetLoader ? nullptr
                                     : std::make_unique<FileSystem>(config.app.assetRoot)),
      m_assetLoader(assetLoader ? assetLoader : m_ownedAssetLoader.get()) {
    init();
    setupGlobalEvents();
  }

  Application::Application(const FlintConfig &config, IAssetLoader &assetLoader)
    : Application(config, &assetLoader) {
  }

  Application::~Application() {
    Application::close();
  }

  void Application::init() {
    if (!Log::isInitialized()) {
      Log::init(m_config.app.appName, m_config.logging.engineLevel,
                m_config.logging.applicationLevel);
    }

    SDL_SetAppMetadata(m_config.app.appName.c_str(), m_config.app.appVersion.c_str(),
                       m_config.app.appIdentifier.c_str());

    m_backend = resolveBackend(m_config.engine.backend);

    if (const char *driver = getGpuDriverHint(m_backend)) {
      SDL_SetHint(SDL_HINT_GPU_DRIVER, driver);
    }
    Uint32 flags = SDL_INIT_VIDEO;
    if (m_config.engine.enableGamepads) {
      flags |= SDL_INIT_GAMEPAD;
    }
    if (m_config.engine.enableHaptics) {
      flags |= SDL_INIT_HAPTIC;
    }

    if (!SDL_Init(flags)) {
      throw std::runtime_error(SDL_GetError());
    }
    if (m_config.engine.enableAudio) {
      if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        FLINT_ENGINE_WARN("Audio unavailable: {} - continuing without audio", SDL_GetError());
        m_config.engine.enableAudio = false;
      }
    }

    if (m_config.engine.initTrueTypeFont) {
      if (!TTF_Init()) {
        throw std::runtime_error("TTF_Init failed");
      }
    }

    m_window = std::make_unique<SdlWindow>(m_config.app, m_backend);
    m_gpuRenderer = std::make_unique<GPURenderer>(m_window.get(), *m_assetLoader,
                                                  getShaderFormat(m_backend));

    m_assetManager = std::make_unique<AssetManager>(*m_assetLoader, m_gpuRenderer->getGPUDevice(),
                                                    m_config.engine.enableAssetHotReload);

    m_uiCanvas = std::make_unique<UICanvas>(*m_gpuRenderer);

    if (m_config.engine.initTrueTypeFont) {
      if (m_config.engine.embedDefaultFont) {
        std::vector<char> fontData(reinterpret_cast<const char *>(Fonts::NotoSansRegular),
                                   reinterpret_cast<const char *>(Fonts::NotoSansRegular) +
                                       Fonts::NotoSansRegularSize);

        m_uiCanvas->loadFont(std::move(fontData), "default", 400);
        m_uiCanvas->setDefaultFont("default");
      } else {
        FLINT_ENGINE_WARN("Application: embedDefaultFont is disabled — "
                          "call loadFont() and setDefaultFont() in onInit() before any UI renders");
      }
    }

    updateDisplayScale();

    m_gpuRenderer->setGPUPresentMode(getPresentMode(m_config.engine.presentMode));

    if (m_config.engine.enableAudio) {
      m_audioEngine.init();
    }

    if (m_config.engine.enableGamepads) {
      InputManager::detectController();
    }

    if (m_gpuRenderer->beginFrame()) {
      m_gpuRenderer->endFrame();
    }
  }

  void Application::setupGlobalEvents() {
    if (!m_window) {
      return;
    }
    m_window->addGlobalEventListener([this](const AppEvent &event) {
      switch (event.type) {
        case EventType::KeyUp:
          {
            if (event.key.keycode == SDLK_F11) {
              if (m_window->isFullscreen()) {
                m_window->setFullscreen(false);
              } else {
                m_window->setFullscreen(true);
              }
            }
            break;
          }
        case EventType::GamepadConnected:
          {
            FLINT_ENGINE_INFO("Global: Gamepad connected");
            InputManager::detectController();
            break;
          }
        case EventType::GamepadDisconnected:
          {
            FLINT_ENGINE_INFO("Global: Gamepad disconnected");
            InputManager::shutdown();
            break;
          }
        case EventType::WindowFocusLost:
          {
            FLINT_ENGINE_INFO("Global: Window focus lost");
            InputManager::shutdown();
            InputManager::resetKeyboardState();
            break;
          }
        case EventType::WindowFocusGained:
          {
            FLINT_ENGINE_INFO("Global: Window focus gained");
            InputManager::detectController();
            InputManager::requestKeyboardRestore();
            m_minimized = false;
            break;
          }
        case EventType::WindowMinimized:
          {
            FLINT_ENGINE_INFO("Global: Window minimized");
            m_minimized = true;
            break;
          }
        case EventType::WindowDisplayScaleChanged:
          {
            updateDisplayScale();
            break;
          }
        case EventType::WindowResized:
          {
            auto            windowSize = m_window->getSize();
            SDL_GPUViewport viewport = {.x = 0,
                                        .y = 0,
                                        .w = static_cast<float>(windowSize.x),
                                        .h = static_cast<float>(windowSize.y),
                                        .min_depth = 0.f,
                                        .max_depth = 1.f};
            m_gpuRenderer->setViewport(viewport);

            if (auto *ctx = getUISystem().getActiveContext()) {
              if (auto *root = ctx->getRoot()) {
                root->setSize({static_cast<float>(std::clamp(windowSize.x, 300, 1000)),
                               static_cast<float>(windowSize.y)});
              }
            }
            break;
          }
        case EventType::Quit:
          {
            FLINT_ENGINE_INFO("Global: Quit requested");
            m_window->close();
            break;
          }
        default:
          {
            break;
          }
      }
      m_uiSystem.handleEvent(event);
    });
  }

  void Application::updateDisplayScale() {
    float scale = SDL_GetWindowDisplayScale(static_cast<SDL_Window *>(m_window->getNativeHandle()));
    m_uiSystem.setDisplayScale(scale);
  }

  void Application::initializeCodeHotReload() {
#if defined(FLINT_ENABLE_CODE_HOT_RELOAD)
    if (!m_config.codeHotReload.enabled) {
      return;
    }

    m_codeHotReloadHost = std::make_unique<Internal::CodeHotReloadHost>();

    if (!m_codeHotReloadHost->initialize(*this, m_stateManager)) {
      FLINT_ENGINE_ERROR("Failed to initialize code hot reload");

      m_codeHotReloadHost.reset();
    }
#endif
  }

  void Application::updateCodeHotReload() {
#if defined(FLINT_ENABLE_CODE_HOT_RELOAD)
    if (m_codeHotReloadHost) {
      m_codeHotReloadHost->update();
    }
#endif
  }

  void Application::shutdownCodeHotReload() {
#if defined(FLINT_ENABLE_CODE_HOT_RELOAD)
    if (m_codeHotReloadHost) {
      m_codeHotReloadHost->shutdown();
      m_codeHotReloadHost.reset();
    }
#endif
  }

  SDL_GPUPresentMode Application::getPresentMode(GRAPHICS_PRESENT_MODE presentMode) {
    SDL_GPUPresentMode desired = SDL_GPU_PRESENTMODE_VSYNC;
    switch (presentMode) {
      case GRAPHICS_PRESENT_MODE::IMMEDIATE:
        desired = SDL_GPU_PRESENTMODE_IMMEDIATE;
        break;
      case GRAPHICS_PRESENT_MODE::VSYNC:
        desired = SDL_GPU_PRESENTMODE_VSYNC;
        break;
      case GRAPHICS_PRESENT_MODE::MAILBOX:
        desired = SDL_GPU_PRESENTMODE_MAILBOX;
        break;
    }
    return desired;
  }

  void Application::run() {
    onInit();

    initializeCodeHotReload();

    m_stateManager.queueTransition(StateManager::TransitionType::REPLACE, createInitialState());
    m_stateManager.applyTransitions();

    Uint64       last = SDL_GetPerformanceCounter();
    const double freq = static_cast<double>(SDL_GetPerformanceFrequency());

    SDL_ShowWindow(static_cast<SDL_Window *>(m_window->getNativeHandle()));

    while (m_window && m_window->isOpen()) {
      const Uint64 now = SDL_GetPerformanceCounter();
      const float  dt = std::min(static_cast<float>((now - last) / freq), 0.25f);
      last = now;

      auto *state = m_stateManager.currentState();
      if (!state) {
        break;
      }

      m_stateManager.handleInput(*m_window);

      m_stateManager.applyTransitions();
      state = m_stateManager.currentState();
      if (!state) {
        break;
      }

      onUpdate(dt);

      updateCodeHotReload();

      m_stateManager.update(dt);

      if (m_assetManager) {
        m_assetManager->update();
      }

      if (!m_minimized && m_gpuRenderer && m_gpuRenderer->beginFrame()) {
        m_stateManager.render(*m_gpuRenderer, *m_window);
        const auto sz = m_window->getSize();
        m_uiCanvas->setScreenSize({static_cast<float>(sz.x), static_cast<float>(sz.y)});
        m_uiSystem.render(*m_uiCanvas);
        m_gpuRenderer->draw([this](RenderQueue &q) { m_uiCanvas->emit(q); });
        m_gpuRenderer->endFrame();
      } else {
        SDL_Delay(1);
      }

      if (m_config.engine.maxFPS > 0.f) {
        const double targetFrameTime = 1.0 / m_config.engine.maxFPS;

        const Uint64 frameEnd = SDL_GetPerformanceCounter();
        const double elapsed = static_cast<double>(frameEnd - now) / freq;

        if (elapsed < targetFrameTime) {
          const double remaining = targetFrameTime - elapsed;

          SDL_DelayPrecise(static_cast<Uint64>(remaining * 1'000'000'000.0));
        }
      }
    }

    onShutdown();

    shutdownCodeHotReload();
  }

  std::string Application::loadUIContent(const std::string &filePath) {
    UIParser parser;
    if (!parser.loadFromFile(filePath, m_assetLoader)) {
      FLINT_ENGINE_ERROR("Failed to load and parse UI file: {}", filePath);
      return "";
    }
    const auto &parsedContexts = parser.getContexts();
    if (parsedContexts.empty()) {
      FLINT_ENGINE_ERROR("UI file loaded, but contained zero <context> layouts: {}", filePath);
      return "";
    }

    UIBuilder builder(*m_assetLoader, m_gpuRenderer->getGPUDevice());
    for (const Context &layoutData : parsedContexts) {
      UIContext *ctx = m_uiSystem.createContext(layoutData.name);
      builder.build(*ctx, layoutData);
    }

    return parsedContexts.front().name;
  }

  void Application::close() {
    InputManager::shutdown();

    m_audioEngine.cleanup();

    m_stateManager.clearStates();

    if (m_window && m_window->isOpen()) {
      m_window->close();
    }
    m_uiCanvas.reset();
    m_assetManager.reset();
    m_gpuRenderer.reset();
    m_window.reset();

    if (m_config.engine.initTrueTypeFont) {
      TTF_Quit();
    }

    SDL_Quit();
  }

}
