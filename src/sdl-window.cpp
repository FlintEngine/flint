#include <iostream>

#include <flint/window/sdl-window.h>

Flint::SdlWindow::SdlWindow(int width, int height, const std::string &title) {
  if (!SDL_SetAppMetadata("DungeonCrawler", "0.4.2", "games.genetic.dungeoncrawler")) {
    spdlog::error("SDL_SetAppMetadata failed: {}", SDL_GetError());
    m_running = false;
    return;
  }
#ifdef __APPLE__
  SDL_SetHint(SDL_HINT_GPU_DRIVER, "METAL");
#else
  SDL_SetHint(SDL_HINT_GPU_DRIVER, "VULKAN");
#endif

  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMEPAD | SDL_INIT_JOYSTICK |
                SDL_INIT_HAPTIC | SDL_INIT_AUDIO)) {
    spdlog::error("SDL_Init failed: {}", SDL_GetError());
    m_running = false;
    return;
  }
  SDL_SetHint(SDL_HINT_RENDER_VSYNC, "1");
  SDL_SetLogPriorities(SDL_LOG_PRIORITY_VERBOSE);

  if (!TTF_Init()) {
    spdlog::error("TTF_Init failed: {}", SDL_GetError());
  } else {
    spdlog::info("TTF_Init initialized");
  }
#ifdef __APPLE__
  m_window = SDL_CreateWindow(title.c_str(), width, height,
                              SDL_WINDOW_METAL | SDL_WINDOW_RESIZABLE);
#else
  m_window = SDL_CreateWindow(title.c_str(), width, height,
                              SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE);
#endif
  if (!m_window) {
    spdlog::error("SDL_CreateWindow failed: {}", SDL_GetError());
    m_running = false;
    return;
  }
}

Flint::SdlWindow::~SdlWindow() {
  if (m_renderer) {
    SDL_DestroyRenderer(m_renderer);
  }
  if (m_window) {
    SDL_DestroyWindow(m_window);
  }
  SDL_Quit();
}

void Flint::SdlWindow::display() {
  SDL_RenderPresent(m_renderer);
}

bool Flint::SdlWindow::isOpen() const {
  return m_running;
}

void Flint::SdlWindow::setMouseCursor(CursorType type) {
}

void Flint::SdlWindow::pollEvents(const std::function<void(const AppEvent &)> &handler) {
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
        break;
      case SDL_EVENT_MOUSE_BUTTON_UP:
        appEvent.type = EventType::MouseButtonUp;
        appEvent.mouseButton.button = event.button.button;
        break;
      case SDL_EVENT_MOUSE_MOTION:
        appEvent.type = EventType::MouseMove;
        appEvent.mouseMove = {(event.motion.x), (event.motion.y)};
        break;
      case SDL_EVENT_GAMEPAD_AXIS_MOTION:
        appEvent.type = EventType::GamepadAxisMove;
        appEvent.gamepadAxis.axis = static_cast<GamepadAxis>(event.gaxis.axis);
        appEvent.gamepadAxis.value = static_cast<float>(event.gaxis.value) / 100.f;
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

void Flint::SdlWindow::addGlobalEventListener(std::function<void(const AppEvent &)> callback) {
  m_globalEventListeners.push_back(callback);
}

bool Flint::SdlWindow::hasFocus() const {
  return SDL_GetWindowFlags(m_window) & SDL_WINDOW_INPUT_FOCUS;
}