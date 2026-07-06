#pragma once
#define SDL_CAMERA_IMPLEMENTATION
#include "camera-backend.h"

#include "flint/math/types.h"

#include <SDL3/SDL.h>

namespace Flint {
  class Camera {
    public:
      Camera() = default;

      Camera(Vec2f viewSize, Vec2f worldSize);

      /**
       * @brief Soft‑lock camera centre on a target (uses current smoothing).
       *
       * @param center Target centre in *world* coordinates.
       *
       * Call once per frame with your player/target centre in *world* coords.
       */
      void setTargetCenter(Vec2f center);

      /** Update logical view size (e.g. after window resize). */
      void setViewSize(Vec2f size);

      /** Update world bounds rectangle. */
      void setWorldSize(Vec2f size);

      /**
       * @brief Adjust smoothing factor (lerp) used by future `setTargetCenter`.
       *
       * @param smoothing 0 = no movement, 1 = instant snap (default 0.25f).
       */
      void update(float smoothing = 0.25f);

      /** Current view rectangle in *world* units. */
      SDL_FRect getViewRect() const;

      /** Center of the current view in *world* units. */
      Vec2f getCenter() const;

      /**
       * @brief Apply zoom to an SDL_Renderer.
       *
       * Equivalent to backend `Camera_ApplyToRenderer()`.
       * **Beware of double scaling**: if you also call worldToScreen()
       * (which multiplies by `zoom`) you’ll scale twice.
       */
      void apply(SDL_Renderer *ren);

      /**
       * @brief Transform world‑space point (or rectangle) to screen‑space.
       *
       * @param wp        world position (width/height ignored).
       * @param screen    *unused*; present so signature matches your prior code.
       * @return          logical renderer pixel coordinates.
       */
      Vec2f worldToScreen(const Vec2f &wp, const Vec2i &screen = {}) const;

      /**
       * @brief Transform screen‑space point back to world‑space.
       *
       * @param sp     logical renderer pixel coords (after zoom).
       * @param screen logical size; unused but keeps API parity.
       */
      Vec2f screenToWorld(const Vec2f &sp, const Vec2i &screen) const;

      /** Set zoom (clamped to \>=0.01 to avoid division‑by‑zero). */
      void setZoom(float zoom);

      /** Current zoom factor. */
      float getZoom() const;

      /**
       * @brief Follow a target but clamp so that the *view* never leaves map.
       *
       * @param targetPos    target world pos (e.g. player centre).
       * @param bufferSize   view size in pixels (logical, not world units).
       * @param mapPixelSize world/map size in pixels.
       * @param smoothing    lerp factor applied this call (0..1).
       */
      void followClamped(const Vec2f &targetPos, const Vec2i &bufferSize, const Vec2i &mapPixelSize,
                         float smoothing = 0.2f);

    private:
      SDL_CAMERA_PREFIX(CameraBackend) m_camera {};
      SDL_FRect m_viewRect{};

      /** Re-compute viewRect after any change to x/y/zoom/screen size. */
      void updateViewRect();
  };
}