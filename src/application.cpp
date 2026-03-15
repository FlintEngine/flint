#include <SDL3/SDL.h>
#include <flint/core/application.h>
#include <flint/graphics/renderer.h>
#include <flint/input/input.h>
#include <flint/window/sdl-window.h>

namespace Flint {

  Application::Application(int width, int height, const std::string &title,
                           IAssetLoader &assetLoader)
    : m_assetLoader(assetLoader) {
    init(width, height, title);
    setupGlobalEvents();
  }

  Application::~Application() {
    Application::close();
  }

  void Application::init(int width, int height, const std::string &title) {
    m_window = std::make_unique<SdlWindow>(width, height, title);
    InputManager::detectController();
    m_gpuRenderer = std::make_unique<GPURenderer>(m_window.get(), m_assetLoader);
    m_audioEngine.init();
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
            spdlog::info("Global: Gamepad connected");
            InputManager::detectController();
            break;
          }
        case EventType::GamepadDisconnected:
          {
            spdlog::info("Global: Gamepad disconnected");
            InputManager::shutdown();
            break;
          }
        case EventType::WindowFocusLost:
          {
            spdlog::info("Global: Window focus lost");
            InputManager::shutdown();
            InputManager::resetKeyboardState();
            break;
          }
        case EventType::WindowFocusGained:
          {
            spdlog::info("Global: Window focus gained");
            InputManager::detectController();
            InputManager::requestKeyboardRestore();
            m_minimized = false;
            break;
          }
        case EventType::WindowMinimized:
          {
            spdlog::info("Global: Window minimized");
            m_minimized = true;
            break;
          }
        case EventType::Quit:
          {
            spdlog::info("Global: Quit requested");
            m_window->close();
            break;
          }
        default:
          {
            break;
          }
      }
    });
  }

  void Application::run() {
    onInit();

    m_stateManager.queueTransition(StateManager::TransitionType::REPLACE, createInitialState());
    m_stateManager.applyTransitions();

    Uint64       last = SDL_GetPerformanceCounter();
    const double freq = static_cast<double>(SDL_GetPerformanceFrequency());

    while (m_window && m_window->isOpen()) {
      const Uint64 now = SDL_GetPerformanceCounter();
      const float  dt = std::min(static_cast<float>((now - last) / freq), 0.1f);
      last = now;

      auto *state = m_stateManager.currentState();
      if (!state) {
        break;
      }

      state->handleInput(*m_window);

      m_stateManager.applyTransitions();
      state = m_stateManager.currentState();
      if (!state) {
        break;
      }

      state->update(dt);

      if (!m_minimized && m_gpuRenderer && m_gpuRenderer->beginFrame()) {
        state->render(*m_gpuRenderer, *m_window);
        m_gpuRenderer->draw();
        m_gpuRenderer->endFrame();
      } else {
        SDL_Delay(1);
      }
    }

    onShutdown();
  }

  void Application::close() {
    InputManager::shutdown();
    m_audioEngine.cleanup();
    m_stateManager.clearStates();
    if (m_window->isOpen()) {
      m_window->close();
    }
    m_gpuRenderer.reset();
  }

}