#pragma once
#define SDL_CAMERA_IMPLEMENTATION
#include "camera-backend.h"
#include "flint/camera/camera-backend.h"
#include "flint/math/types.h"

#include <algorithm>

#include <SDL3/SDL.h>

namespace Flint {
  class Camera {
    public:
      Camera() = default;

      Camera(Vec2f viewSize, Vec2f worldSize) {
        SDL_CAMERA_PREFIX(Camera_Init)(&m_camera, static_cast<int>(viewSize.x),
                                       static_cast<int>(viewSize.y));
        m_camera.bounds = {0, 0, worldSize.x, worldSize.y};
        updateViewRect();
      }

      /**
       * @brief Soft‑lock camera centre on a target (uses current smoothing).
       *
       * @param center Target centre in *world* coordinates.
       *
       * Call once per frame with your player/target centre in *world* coords.
       */
      void setTargetCenter(Vec2f center) {
        SDL_CAMERA_PREFIX(Camera_Follow)(&m_camera, center.x, center.y);
        updateViewRect();
      }

      /** Update logical view size (e.g. after window resize). */
      void setViewSize(Vec2f size) {
        m_camera.screen_w = static_cast<int>(size.x);
        m_camera.screen_h = static_cast<int>(size.y);
        updateViewRect();
      }

      /** Update world bounds rectangle. */
      void setWorldSize(Vec2f size) {
        m_camera.bounds = {0, 0, size.x, size.y};
        updateViewRect();
      }

      /**
       * @brief Adjust smoothing factor (lerp) used by future `setTargetCenter`.
       *
       * @param smoothing 0 = no movement, 1 = instant snap (default 0.25f).
       */
      void update(float smoothing = 0.25f) {
        m_camera.lerp = std::clamp(smoothing, 0.f, 1.f);
      }

      /** Current view rectangle in *world* units. */
      SDL_FRect getViewRect() const {
        return m_viewRect;
      }

      /** Center of the current view in *world* units. */
      Vec2f getCenter() const {
        return {m_camera.x + m_viewRect.w * 0.5f, m_camera.y + m_viewRect.h * 0.5f};
      }

      /**
       * @brief Apply zoom to an SDL_Renderer.
       *
       * Equivalent to backend `Camera_ApplyToRenderer()`.
       * **Beware of double scaling**: if you also call worldToScreen()
       * (which multiplies by `zoom`) you’ll scale twice.
       */
      void apply(SDL_Renderer *ren) {
        SDL_CAMERA_PREFIX(Camera_ApplyToRenderer)(&m_camera, ren);
      }

      /**
       * @brief Transform world‑space point (or rectangle) to screen‑space.
       *
       * @param wp        world position (width/height ignored).
       * @param screen    *unused*; present so signature matches your prior code.
       * @return          logical renderer pixel coordinates.
       */
      Vec2f worldToScreen(const Vec2f &wp, const Vec2i &screen = {}) const {
        SDL_FRect r = SDL_CAMERA_PREFIX(Camera_WorldToScreen)(&m_camera, {wp.x, wp.y, 0, 0});
        return {r.x, r.y};
      }

      /**
       * @brief Transform screen‑space point back to world‑space.
       *
       * @param sp     logical renderer pixel coords (after zoom).
       * @param screen logical size; unused but keeps API parity.
       */
      Vec2f screenToWorld(const Vec2f &sp, const Vec2i &screen) const {
        return {m_camera.x + sp.x / m_camera.zoom, m_camera.y + sp.y / m_camera.zoom};
      }

      /** Set zoom (clamped to \>=0.01 to avoid division‑by‑zero). */
      void setZoom(float zoom) {
        m_camera.zoom = std::max(0.01f, zoom);
        updateViewRect();
      }

      /** Current zoom factor. */
      float getZoom() const {
        return m_camera.zoom;
      }

      /**
       * @brief Follow a target but clamp so that the *view* never leaves map.
       *
       * @param targetPos    target world pos (e.g. player centre).
       * @param bufferSize   view size in pixels (logical, not world units).
       * @param mapPixelSize world/map size in pixels.
       * @param smoothing    lerp factor applied this call (0..1).
       */
      void followClamped(const Vec2f &targetPos, const Vec2i &bufferSize, const Vec2i &mapPixelSize,
                         float smoothing = 0.2f) {
        Vec2f centre = targetPos;

        float halfViewX = bufferSize.x * 0.5f;
        float left = halfViewX;
        float right = mapPixelSize.x - halfViewX;

        if (right <= left) {
          centre.x = mapPixelSize.x * 0.5f;
        } else {
          centre.x = std::clamp(centre.x, left, right);
        }

        float halfViewY = bufferSize.y * 0.5f;
        float top = halfViewY;
        float bottom = mapPixelSize.y - halfViewY;

        if (bottom <= top) {  // world shorter than view
          centre.y = mapPixelSize.y * 0.5f;
        } else {
          centre.y = std::clamp(centre.y, top, bottom);
        }
        m_camera.lerp = std::clamp(smoothing, 0.f, 1.f);
        SDL_CAMERA_PREFIX(Camera_Follow)(&m_camera, centre.x, centre.y);
        updateViewRect();
      }

    private:
      SDL_CAMERA_PREFIX(CameraBackend) m_camera {};
      SDL_FRect m_viewRect{};

      /** Re-compute viewRect after any change to x/y/zoom/screen size. */
      void updateViewRect() {
        m_viewRect.x = m_camera.x;
        m_viewRect.y = m_camera.y;
        m_viewRect.w = m_camera.screen_w / m_camera.zoom;
        m_viewRect.h = m_camera.screen_h / m_camera.zoom;
      }
  };
}