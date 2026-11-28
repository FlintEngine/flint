// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/core/api.h"
#include "flint/input/event.h"
#include "flint/window/IWindow.h"

#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_keycode.h>

#include <set>

namespace Flint {
  /**
   * @brief Immutable snapshot of all input device states at a single point in time.
   *
   * Produced by InputManager::pollCurrentState().  Callers compare snapshots
   * frame-to-frame to detect pressed/released transitions.
   */
  struct InputSnapshot {
      std::set<SDL_Keycode>          keysDown;           /**< All keyboard keys currently held. */
      std::set<Flint::GamepadButton> buttonsDown;        /**< All gamepad buttons currently held. */
      Vec2f                          leftStick{0, 0};    /**< Left stick position in [-1, 1]. */
      Vec2f                          rightStick{0, 0};   /**< Right stick position in [-1, 1]. */
      float                          rightTrigger = 0.f; /**< Right trigger value in [0, 1]. */
  };

  /**
   * @brief Namespace encapsulating all input polling and gamepad management.
   *
   * Call detectController() once at startup and updateInputSource() each frame
   * to keep isControllerActive in sync with recent hardware activity.
   */
  namespace InputManager {
    /** @brief True when the most recently active input source was a gamepad. */
    extern FLINT_API bool isControllerActive;

    /** @brief Handle to the currently open gamepad, or nullptr if none is connected. */
    extern FLINT_API SDL_Gamepad *g_gamepad;

    /**
     * @brief Build a snapshot of the current state of all input devices.
     *
     * Queries SDL directly for keyboard state and, if g_gamepad is non-null,
     * for gamepad buttons and axes.  Each call is independent of prior calls.
     *
     * @return An InputSnapshot capturing keyboard keys, gamepad buttons,
     *         analogue sticks, and the right trigger.
     */
    FLINT_API InputSnapshot pollCurrentState();

    /**
     * @brief Return the set of keyboard keys that are currently held down.
     *
     * Convenience wrapper that ignores gamepad state.
     *
     * @return A set of SDL_Keycode values for all currently pressed keys.
     */
    FLINT_API std::set<SDL_Keycode> pollKeyboardState();

    /**
     * @brief Detect and open the first available gamepad.
     *
     * Enumerates attached controllers and opens the first one found, storing
     * the handle in g_gamepad and setting isControllerActive to true.  Safe
     * to call when a controller is already open; the existing handle is reused.
     */
    FLINT_API void detectController();

    /**
     * @brief Update isControllerActive based on recent device activity.
     *
     * Inspects keyboard, mouse, and gamepad activity this frame:
     * - Any keyboard or mouse activity → isControllerActive = false.
     * - Any gamepad button or axis activity → isControllerActive = true.
     *
     * Does nothing if @p window is not currently open.
     *
     * @param window The window whose open state gates input processing.
     */
    FLINT_API void updateInputSource(const IWindow &window);

    /**
     * @brief Trigger a rumble effect on the active gamepad.
     *
     * Clamps both strength parameters to [0, 1], converts to the 16-bit range
     * expected by SDL, and invokes the SDL rumble API.  No-op if g_gamepad is nullptr.
     *
     * @param lowFrequencyStrength  Intensity of the low-frequency motor in [0, 1].
     * @param highFrequencyStrength Intensity of the high-frequency motor in [0, 1].
     * @param durationMs            Duration in milliseconds.
     */
    FLINT_API void rumble(float lowFrequencyStrength, float highFrequencyStrength,
                          Uint32 durationMs);

    /**
     * @brief Reset SDL's internal keyboard state, clearing any stuck keys.
     *
     * Call after focus changes or synthetic input injection to ensure the next
     * poll reflects actual hardware state.
     */
    FLINT_API void resetKeyboardState();

    /**
     * @brief Shut down the input system and release all resources.
     *
     * Closes the active gamepad (if any) and clears g_gamepad.  Gamepad
     * operations become no-ops until detectController() is called again.
     */
    FLINT_API void shutdown();

    /**
     * @brief Schedule a one-shot keyboard state restore.
     *
     * Sets an internal flag that is consumed by consumeKeyboardRestoreRequest().
     * Intended for use when an external event (e.g. focus change) requires a
     * keyboard state refresh on the next frame.  Thread-safe.
     */
    FLINT_API void requestKeyboardRestore();

    /**
     * @brief Consume and return any pending keyboard-restore request.
     *
     * Returns true once for each prior call to requestKeyboardRestore(), then
     * resets the internal flag so subsequent calls return false until a new
     * request is made.
     *
     * @return true if a restore was requested since the last check.
     */
    FLINT_API bool consumeKeyboardRestoreRequest();

    static constexpr float AXIS_MAX_POSITIVE = 32767.f;
    static constexpr float AXIS_MAX_NEGATIVE = 32768.f;
  }
}
