#pragma once

#include "flint/math/types.h"

#include <cstdint>
#include <functional>
#include <string>

namespace Flint {
  class UIRenderer;

  enum class UIInputMode {
    Mouse,
    Keyboard,
    Gamepad
  };

  enum class UIAxis {
    Horizontal,
    Vertical
  };

  enum class UILayoutDirection {
    None,
    Horizontal,
    Vertical
  };

  enum class UIAlign {
    Start,
    Center,
    End,
    Stretch
  };

  enum class UIVisibility : std::uint8_t {
    Visible,
    Hidden
  };

  struct UIPadding {
      float top = 0.0f;
      float left = 0.0f;
      float right = 0.0f;
      float bottom = 0.0f;
  };

  struct UIMargin {
      float top = 0.0f;
      float left = 0.0f;
      float right = 0.0f;
      float bottom = 0.0f;
  };

  struct UISize {
      float width = 0.0f;
      float height = 0.0f;
  };

  struct UIConstraints {
      Vec2f minSize{};
      Vec2f maxSize{};
      float scale = 1.f;

      UIRenderer *renderer = nullptr;
  };

}