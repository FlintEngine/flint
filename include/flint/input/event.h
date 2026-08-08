// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once
#include "flint/math/types.h"

#include <SDL3/SDL_keycode.h>

#include <cstdint>

namespace Flint {
  /**
   * @brief Identifies the category of a dispatched application event.
   */
  enum class EventType {
    Quit,                      /**< User or OS requested application exit. */
    KeyDown,                   /**< A keyboard key was pressed. */
    KeyUp,                     /**< A keyboard key was released. */
    MouseMove,                 /**< The mouse cursor was moved. */
    MouseButtonDown,           /**< A mouse button was pressed. */
    MouseButtonUp,             /**< A mouse button was released. */
    GamepadAxisMove,           /**< A gamepad analogue axis changed value. */
    GamepadButtonPressed,      /**< A gamepad button was pressed. */
    GamepadButtonReleased,     /**< A gamepad button was released. */
    GamepadConnected,          /**< A gamepad was plugged in. */
    GamepadDisconnected,       /**< A gamepad was unplugged. */
    WindowResized,             /**< The application window was resized. */
    WindowFocusLost,           /**< The application window lost input focus. */
    WindowFocusGained,         /**< The application window gained input focus. */
    WindowMoved,               /**< The application window was moved. */
    WindowMinimized,           /**< The application window was minimized. */
    WindowDisplayScaleChanged, /**< The application display scale was changed. */
    Unknown                    /**< An unrecognized SDL event. */
  };

  /**
   * @brief Identifies a specific axis on a connected gamepad.
   */
  enum class GamepadAxis {
    unknown = -1, /**< Unrecognised axis. */
    leftX,        /**< Left thumbstick horizontal axis. */
    leftY,        /**< Left thumbstick vertical axis. */
    rightX,       /**< Right thumbstick horizontal axis. */
    rightY,       /**< Right thumbstick vertical axis. */
    leftTrigger,  /**< Left analogue trigger. */
    rightTrigger  /**< Right analogue trigger. */
  };

  /**
   * @brief Identifies a specific button on a connected gamepad.
   *
   * Button names follow the SDL3 cross-platform layout convention
   * (south = bottom face button, etc.).
   */
  enum class GamepadButton {
    unknown = -1,
    south,         /**< Bottom face button (A / Cross). */
    east,          /**< Right face button (B / Circle). */
    west,          /**< Left face button (X / Square). */
    north,         /**< Top face button (Y / Triangle). */
    back,          /**< Back / Select button. */
    guide,         /**< Guide / Home / Logo button. */
    start,         /**< Start / Options button. */
    leftStick,     /**< Left thumbstick click (L3). */
    rightStick,    /**< Right thumbstick click (R3). */
    leftShoulder,  /**< Left bumper (LB / L1). */
    rightShoulder, /**< Right bumper (RB / R1). */
    dpadUp,
    dpadDown,
    dpadLeft,
    dpadRight,
    misc1,
    rightPaddle1,
    leftPaddle1,
    rightPaddle2,
    leftPaddle2,
    touchpad,
    misc2,
    misc3,
    misc4,
    misc5,
    misc6,
  };

  /**
   * @brief A tagged union representing a single application input or window event.
   *
   * The active union member is determined by the @c type field.  Access the
   * appropriate sub-struct after checking @c type.
   */
  struct AppEvent {
      EventType type; /**< Discriminator for which union member is active. */

      union {
          /** @brief Data for GamepadAxisMove events. */
          struct {
              GamepadAxis axis;  /**< Which axis changed. */
              float       value; /**< New axis value in [-1, 1] (triggers in [0, 1]). */
          } gamepadAxis;

          /** @brief Data for GamepadButtonPressed / GamepadButtonReleased events. */
          struct {
              GamepadButton button; /**< Which button changed state. */
          } gamepadButton;

          /** @brief Data for KeyDown / KeyUp events. */
          struct {
              SDL_Keycode keycode; /**< SDL virtual key identifier. */
          } key;

          /** @brief Data for MouseMove events. */
          struct {
              Vec2<float> position; /**< Cursor position in window-space pixels. */
          } mouseMove;

          /** @brief Data for MouseButtonDown / MouseButtonUp events. */
          struct {
              uint8_t button;   /**< SDL mouse button index. */
              Vec2f   position; /**<Screen-space pixel coordinates of the cursor at the exact frame
                                   fraction of the click. */
          } mouseButton;
      };
  };
}
