#include "flint/ui/ui-event.h"

#include "flint/input/event.h"

#include <SDL3/SDL_mouse.h>

namespace Flint {

  static constexpr float AXIS_NAV_THRESHOLD = 0.5f;

  UIEvent toUiEvent(const AppEvent &event) {
    UIEvent out{};

    switch (event.type) {
      case EventType::MouseMove:
        {
          out.type = UIEventType::MouseMove;
          out.source = UIInputSource::Mouse;
          out.mousePosition = event.mouseMove.position;
          break;
        }

      case EventType::MouseButtonDown:
        {
          out.type = UIEventType::MouseButtonDown;
          out.source = UIInputSource::Mouse;
          out.mouseButton = event.mouseButton.button;

          float mx = 0.f, my = 0.f;
          SDL_GetMouseState(&mx, &my);
          out.mousePosition = {mx, my};
          break;
        }

      case EventType::MouseButtonUp:
        {
          out.type = UIEventType::MouseButtonUp;
          out.source = UIInputSource::Mouse;
          out.mouseButton = event.mouseButton.button;
          float mx = 0.f, my = 0.f;
          SDL_GetMouseState(&mx, &my);
          out.mousePosition = {mx, my};
          break;
        }

      case EventType::KeyDown:
        {
          out.type = UIEventType::KeyDown;
          out.source = UIInputSource::Keyboard;
          out.keycode = event.key.keycode;
          switch (event.key.keycode) {
            case SDLK_W:
            case SDLK_UP:
              {
                out.type = UIEventType::NavigateUp;
                break;
              }
            case SDLK_S:
            case SDLK_DOWN:
              {
                out.type = UIEventType::NavigateDown;
                break;
              }
            case SDLK_A:
            case SDLK_LEFT:
              {
                out.type = UIEventType::NavigateLeft;
                break;
              }
            case SDLK_D:
            case SDLK_RIGHT:
              {
                out.type = UIEventType::NavigateRight;
                break;
              }
            case SDLK_RETURN:
            case SDLK_RETURN2:
            case SDLK_KP_ENTER:
            case SDLK_SPACE:
              {
                out.type = UIEventType::Submit;
                break;
              }
            case SDLK_ESCAPE:
              {
                out.type = UIEventType::Cancel;
                break;
              }
            default:
              {
                out.type = UIEventType::KeyDown;
                break;
              }
          }
          break;
        }

      case EventType::KeyUp:
        {
          out.type = UIEventType::KeyUp;
          out.source = UIInputSource::Keyboard;
          out.keycode = event.key.keycode;
          break;
        }

      case EventType::GamepadButtonPressed:
        {
          out.source = UIInputSource::Gamepad;
          switch (event.gamepadButton.button) {
            case GamepadButton::south:
              {
                out.type = UIEventType::Submit;
                break;
              }
            case GamepadButton::east:
              {
                out.type = UIEventType::Cancel;
                break;
              }
            case GamepadButton::dpadUp:
              {
                out.type = UIEventType::NavigateUp;
                break;
              }
            case GamepadButton::dpadDown:
              {
                out.type = UIEventType::NavigateDown;
                break;
              }
            case GamepadButton::dpadLeft:
              {
                out.type = UIEventType::NavigateLeft;
                break;
              }
            case GamepadButton::dpadRight:
              {
                out.type = UIEventType::NavigateRight;
                break;
              }
            default:
              {
                out.type = UIEventType::None;
                break;
              }
          }
          break;
        }

      case EventType::GamepadAxisMove:
        {
          if (event.gamepadAxis.axis == GamepadAxis::leftY) {
            if (event.gamepadAxis.value > AXIS_NAV_THRESHOLD) {
              out.type = UIEventType::NavigateDown;
              out.source = UIInputSource::Gamepad;
            } else if (event.gamepadAxis.value < -AXIS_NAV_THRESHOLD) {
              out.type = UIEventType::NavigateUp;
              out.source = UIInputSource::Gamepad;
            }
          } else if (event.gamepadAxis.axis == GamepadAxis::leftX) {
            if (event.gamepadAxis.value > AXIS_NAV_THRESHOLD) {
              out.type = UIEventType::NavigateRight;
              out.source = UIInputSource::Gamepad;
            } else if (event.gamepadAxis.value < -AXIS_NAV_THRESHOLD) {
              out.type = UIEventType::NavigateLeft;
              out.source = UIInputSource::Gamepad;
            }
          }
          break;
        }

      default:
        {
          out.type = UIEventType::None;
          break;
        }
    }

    return out;
  }

}
