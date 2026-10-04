// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/input/input.h"

#include "flint/core/log.h"

#include <SDL3/SDL.h>

#include <atomic>

namespace Flint {
  namespace InputManager {
    static std::set<SDL_Keycode> pollKeyboardKeys() {
      std::set<SDL_Keycode> keysDown;

      SDL_PumpEvents();
      const bool *keyState = SDL_GetKeyboardState(nullptr);
      SDL_Keymod  modstate = SDL_GetModState();

      for (int i = 0; i < SDL_SCANCODE_COUNT; i++) {
        if (keyState[i]) {
          SDL_Keycode keyCode = SDL_GetKeyFromScancode(static_cast<SDL_Scancode>(i), modstate,
                                                       true);
          keysDown.insert(keyCode);
        }
      }

      return keysDown;
    }

    bool         isControllerActive = false;
    SDL_Gamepad *g_gamepad = nullptr;

    InputSnapshot pollCurrentState() {
      InputSnapshot inputSnapshot;

      inputSnapshot.keysDown = pollKeyboardKeys();

      if (g_gamepad) {
        for (int i = 0; i < SDL_GAMEPAD_BUTTON_COUNT; i++) {
          if (SDL_GetGamepadButton(g_gamepad, static_cast<SDL_GamepadButton>(i))) {
            inputSnapshot.buttonsDown.insert(static_cast<Flint::GamepadButton>(i));
          }
        }
        float leftStickRawX = static_cast<float>(
            SDL_GetGamepadAxis(g_gamepad, SDL_GAMEPAD_AXIS_LEFTX));
        float leftStickRawY = static_cast<float>(
            SDL_GetGamepadAxis(g_gamepad, SDL_GAMEPAD_AXIS_LEFTY));
        inputSnapshot.leftStick.x = leftStickRawX < 0.f ? leftStickRawX / AXIS_MAX_NEGATIVE
                                                        : leftStickRawX / AXIS_MAX_POSITIVE;
        inputSnapshot.leftStick.y = leftStickRawY < 0.f ? leftStickRawY / AXIS_MAX_NEGATIVE
                                                        : leftStickRawY / AXIS_MAX_POSITIVE;

        float rightStickRawX = static_cast<float>(
            SDL_GetGamepadAxis(g_gamepad, SDL_GAMEPAD_AXIS_RIGHTX));
        float rightStickRawY = static_cast<float>(
            SDL_GetGamepadAxis(g_gamepad, SDL_GAMEPAD_AXIS_RIGHTY));
        inputSnapshot.rightStick.x = rightStickRawX < 0.f ? rightStickRawX / AXIS_MAX_NEGATIVE
                                                          : rightStickRawX / AXIS_MAX_POSITIVE;
        inputSnapshot.rightStick.y = rightStickRawY < 0.f ? rightStickRawY / AXIS_MAX_NEGATIVE
                                                          : rightStickRawY / AXIS_MAX_POSITIVE;
        inputSnapshot.rightTrigger = static_cast<float>(SDL_GetGamepadAxis(
                                         g_gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)) /
                                     AXIS_MAX_POSITIVE;
      }

      return inputSnapshot;
    }

    std::set<SDL_Keycode> pollKeyboardState() {
      return pollKeyboardKeys();
    }

    void detectController() {
      int             count = 0;
      SDL_JoystickID *joysticks = SDL_GetJoysticks(&count);
      if (!joysticks) {
        FLINT_ENGINE_WARN("No joysticks found: {}", SDL_GetError());
        return;
      }

      for (int i = 0; i < count; ++i) {
        SDL_JoystickID id = joysticks[i];
        if (SDL_IsGamepad(id)) {
          g_gamepad = SDL_OpenGamepad(id);
          if (g_gamepad) {
            FLINT_ENGINE_INFO("Opened gamepad: {}", SDL_GetJoystickNameForID(id));
            isControllerActive = true;
          } else {
            FLINT_ENGINE_WARN("Failed to open gamepad: {}", SDL_GetError());
          }
          break;
        }
      }
      SDL_free(joysticks);
    }

    void updateInputSource(const Flint::IWindow &window) {
      if (!window.isOpen()) {
        return;
      }

      static float s_lastMouseX = -1.f, s_lastMouseY = -1.f;

      const bool *keyboardState = SDL_GetKeyboardState(nullptr);
      for (int i = 0; i < SDL_SCANCODE_COUNT; ++i) {
        if (keyboardState[i]) {
          isControllerActive = false;
          return;
        }
      }

      Uint32 mouseButtons = SDL_GetMouseState(nullptr, nullptr);
      if (mouseButtons != 0) {
        isControllerActive = false;
        return;
      }
      float mouseX, mouseY;
      SDL_GetMouseState(&mouseX, &mouseY);
      if (mouseX != s_lastMouseX || mouseY != s_lastMouseY) {
        isControllerActive = false;
        s_lastMouseX = mouseX;
        s_lastMouseY = mouseY;
        return;
      }

      if (g_gamepad) {
        for (int button = 0; button < SDL_GAMEPAD_BUTTON_COUNT; ++button) {
          if (SDL_GetGamepadButton(g_gamepad, static_cast<SDL_GamepadButton>(button))) {
            isControllerActive = true;
            return;
          }
        }

        for (int axis = 0; axis < SDL_GAMEPAD_AXIS_COUNT; ++axis) {
          Sint16 value = SDL_GetGamepadAxis(g_gamepad, static_cast<SDL_GamepadAxis>(axis));
          if (std::abs(value) > 4000) {
            isControllerActive = true;
            return;
          }
        }
      }
    }

    void rumble(float lowFrequencyStrength, float highFrequencyStrength, Uint32 durationMs) {
      if (g_gamepad) {
        if (lowFrequencyStrength < 0.0f) {
          lowFrequencyStrength = 0.0f;
        }
        if (lowFrequencyStrength > 1.0f) {
          lowFrequencyStrength = 1.0f;
        }
        if (highFrequencyStrength < 0.0f) {
          highFrequencyStrength = 0.0f;
        }
        if (highFrequencyStrength > 1.0f) {
          highFrequencyStrength = 1.0f;
        }

        Uint16 lowFreq = static_cast<Uint16>(lowFrequencyStrength * 0xFFFF);
        Uint16 highFreq = static_cast<Uint16>(highFrequencyStrength * 0xFFFF);

        if (SDL_RumbleGamepad(g_gamepad, lowFreq, highFreq, durationMs) != 0) {
          FLINT_ENGINE_WARN("Failed to rumble: {}", SDL_GetError());
        }
      }
    }

    void shutdown() {
      if (g_gamepad) {
        SDL_CloseGamepad(g_gamepad);
        g_gamepad = nullptr;
      }
    }

    void resetKeyboardState() {
      SDL_ResetKeyboard();
    }

    static std::atomic_bool g_keyboardRestoreRequested{false};

    void requestKeyboardRestore() {
      g_keyboardRestoreRequested.store(true, std::memory_order_relaxed);
    }

    bool consumeKeyboardRestoreRequest() {
      return g_keyboardRestoreRequested.exchange(false, std::memory_order_relaxed);
    }
  }
}
