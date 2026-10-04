// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once
#include "flint/graphics/types/color.h"
#include "flint/input/event.h"
#include "flint/math/types.h"

#include <functional>
#include <string>

namespace Flint {
  /**
   * @brief Mouse cursor shapes that can be set on the window.
   */
  enum class CursorType {
    Arrow, /**< Standard arrow cursor. */
    Hand   /**< Hand / pointer cursor (e.g. for clickable UI elements). */
  };

  /**
   * @brief Abstract interface for a platform window.
   *
   * Provides event polling, display/present, mouse queries, and window
   * manipulation.  The concrete implementation (SdlWindow) also implements
   * IGPUContext so the renderer can obtain GPU handles through this interface.
   */
  class IWindow {
    public:
      /**
       * @brief Present the current frame to the screen.
       */
      virtual void display() = 0;

      /**
       * @brief Set the mouse cursor shape.
       *
       * @param type Desired cursor shape.
       */
      virtual void setMouseCursor(CursorType type) = 0;

      /**
       * @brief Return true if the window is open and the application should keep running.
       */
      virtual bool isOpen() const = 0;

      /**
       * @brief Poll all pending OS events and dispatch them to @p handler.
       *
       * @param handler Callback invoked once for each pending AppEvent.
       */
      virtual void pollEvents(const std::function<void(const AppEvent &)> &handler) = 0;

      /**
       * @brief Set the window title bar text.
       *
       * @param name New title string.
       */
      virtual void setTitle(const std::string &name) = 0;

      /**
       * @brief Request that the window close.
       *
       * isOpen() will return false after this call.
       */
      virtual void close() = 0;
      virtual ~IWindow() = default;

      /**
       * @brief Return the current mouse cursor position in window-space pixels.
       */
      virtual Vec2f getMousePosition() const = 0;

      /**
       * @brief Return the current mouse cursor position in window-space pixels.
       */
      virtual Vec2f mapPixelToCoords(Vec2f pixel) const = 0;

      /**
       * @brief Return the current window size in pixels.
       */
      virtual Vec2i getSize() const = 0;

      /**
       * @brief Register a global event listener that receives every polled event.
       *
       * Multiple listeners can be registered; they are called in registration order.
       *
       * @param callback Listener invoked for each AppEvent.
       */
      virtual void addGlobalEventListener(std::function<void(const AppEvent &)> callback) = 0;

      /**
       * @brief Return true if the window currently has input focus.
       */
      virtual bool hasFocus() const = 0;

      /**
       * @brief Return the platform-native window handle (e.g. HWND, SDL_Window*).
       *
       * Cast to the appropriate platform type when needed.
       *
       * @return Opaque native handle as void*.
       */
      virtual void *getNativeHandle() const = 0;

      /**
       * @brief Return true if the window is currently in fullscreen mode.
       */
      virtual bool isFullscreen() const = 0;

      /**
       * @brief Enter or exit fullscreen mode.
       *
       * @param fullscreen true to enter fullscreen, false to restore windowed mode.
       */
      virtual void setFullscreen(bool fullscreen) = 0;
  };
}
