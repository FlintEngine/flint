// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/window/sdl-window.h"

#include "flint/input/input.h"

#include <iostream>

namespace Flint {

  SdlWindow::SdlWindow(const ApplicationConfig &config, GRAPHICS_BACKEND backend) {
    Uint32 flags = SDL_WINDOW_HIGH_PIXEL_DENSITY;

    if (backend == GRAPHICS_BACKEND::METAL) {
      flags |= SDL_WINDOW_METAL;
    } else if (backend == GRAPHICS_BACKEND::VULKAN) {
      flags |= SDL_WINDOW_VULKAN;
    }
    if (config.resizable) {
      flags |= SDL_WINDOW_RESIZABLE;
    }

    if (config.fullscreen) {
      flags |= SDL_WINDOW_FULLSCREEN;
    }

    flags |= SDL_WINDOW_HIDDEN;

    m_window = SDL_CreateWindow(config.windowTitle.c_str(), config.width, config.height, flags);

    if (!m_window) {
      FLINT_ENGINE_ERROR("SDL_CreateWindow failed: {}", SDL_GetError());
      m_running = false;
      throw std::runtime_error(SDL_GetError());
    }
  }

  SdlWindow::~SdlWindow() {
    if (m_renderer) {
      SDL_DestroyRenderer(m_renderer);
    }
    if (m_window) {
      SDL_DestroyWindow(m_window);
    }
  }

  void SdlWindow::display() {
    SDL_RenderPresent(m_renderer);
  }

  bool SdlWindow::isOpen() const {
    return m_running;
  }

  void SdlWindow::setMouseCursor(CursorType type) {
  }

  void SdlWindow::pollEvents(const std::function<void(const AppEvent &)> &handler) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      AppEvent appEvent{};
      SDL_UpdateGamepads();
      switch (event.type) {
        case SDL_EVENT_QUIT:
          m_running = false;
          appEvent.type = EventType::Quit;
          break;
        case SDL_EVENT_KEY_DOWN:
          appEvent.type = EventType::KeyDown;
          appEvent.key.keycode = event.key.key;
          break;
        case SDL_EVENT_KEY_UP:
          appEvent.type = EventType::KeyUp;
          appEvent.key.keycode = event.key.key;
          break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
          appEvent.type = EventType::MouseButtonDown;
          appEvent.mouseButton.button = event.button.button;
          appEvent.mouseButton.position = {event.button.x * SDL_GetWindowPixelDensity(m_window),
                                           event.button.y * SDL_GetWindowPixelDensity(m_window)};
          break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
          appEvent.type = EventType::MouseButtonUp;
          appEvent.mouseButton.button = event.button.button;
          appEvent.mouseButton.position = {event.button.x * SDL_GetWindowPixelDensity(m_window),
                                           event.button.y * SDL_GetWindowPixelDensity(m_window)};
          break;
        case SDL_EVENT_MOUSE_MOTION:
          appEvent.type = EventType::MouseMove;
          appEvent.mouseMove = {event.motion.x * SDL_GetWindowPixelDensity(m_window),
                                event.motion.y * SDL_GetWindowPixelDensity(m_window)};
          break;
        case SDL_EVENT_GAMEPAD_AXIS_MOTION:
          appEvent.type = EventType::GamepadAxisMove;
          appEvent.gamepadAxis.axis = static_cast<GamepadAxis>(event.gaxis.axis);
          {
            const float rawValue = static_cast<float>(event.gaxis.value);
            appEvent.gamepadAxis.value = (rawValue < 0.f)
                                             ? (rawValue / InputManager::AXIS_MAX_NEGATIVE)
                                             : (rawValue / InputManager::AXIS_MAX_POSITIVE);
          }
          break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
          appEvent.type = EventType::GamepadButtonPressed;
          appEvent.gamepadButton.button = static_cast<GamepadButton>(event.gbutton.button);
          break;
        case SDL_EVENT_GAMEPAD_BUTTON_UP:
          appEvent.type = EventType::GamepadButtonReleased;
          appEvent.gamepadButton.button = static_cast<GamepadButton>(event.gbutton.button);
          break;
        case SDL_EVENT_GAMEPAD_ADDED:
          appEvent.type = EventType::GamepadConnected;
          break;
        case SDL_EVENT_GAMEPAD_REMOVED:
          appEvent.type = EventType::GamepadDisconnected;
          break;
        case SDL_EVENT_WINDOW_RESIZED:
          appEvent.type = EventType::WindowResized;
          break;
        case SDL_EVENT_WINDOW_FOCUS_GAINED:
          appEvent.type = EventType::WindowFocusGained;
          break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
          appEvent.type = EventType::WindowFocusLost;
          break;
        case SDL_EVENT_WINDOW_MOVED:
          appEvent.type = EventType::WindowMoved;
          break;
        case SDL_EVENT_WINDOW_MINIMIZED:
          appEvent.type = EventType::WindowMinimized;
          break;
        case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
          appEvent.type = EventType::WindowDisplayScaleChanged;
          break;
        default:
          appEvent.type = EventType::Unknown;
          break;
      }

      for (const auto &listener : m_globalEventListeners) {
        listener(appEvent);
      }
      handler(appEvent);
    }
  }

  void SdlWindow::addGlobalEventListener(std::function<void(const AppEvent &)> callback) {
    m_globalEventListeners.push_back(callback);
  }

  bool SdlWindow::hasFocus() const {
    return SDL_GetWindowFlags(m_window) & SDL_WINDOW_INPUT_FOCUS;
  }
}
