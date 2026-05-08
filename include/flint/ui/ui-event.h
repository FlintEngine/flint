#pragma once

#include "flint/input/event.h"
#include "flint/math/types.h"
#include "flint/ui/ui-types.h"

#include <SDL3/SDL_keycode.h>

namespace Flint {

  enum class UIEventType {
    None,
    MouseMove,
    MouseButtonDown,
    MouseButtonUp,
    KeyDown,
    KeyUp,
    NavigateUp,
    NavigateDown,
    NavigateLeft,
    NavigateRight,
    Submit,
    Cancel
  };

  enum class UIInputSource {
    Unknown,
    Mouse,
    Keyboard,
    Gamepad
  };

  struct UIEvent {
      UIEventType   type = UIEventType::None;
      UIInputSource source = UIInputSource::Unknown;

      Flint::Vec2f mousePosition{};
      int          mouseButton = 0;
      SDL_Keycode  keycode = SDLK_UNKNOWN;
  };

  [[nodiscard]] UIEvent toUiEvent(const AppEvent &event);

}