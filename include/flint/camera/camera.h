// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/core/api.h"
#include "flint/math/types.h"

namespace Flint {

  class Camera {
    public:
      Camera() = default;

      FLINT_API Camera(Vec2f viewSize, Vec2f worldSize);

      /**
       * @brief Soft-lock camera center on a target (uses current smoothing).
       *
       * @param center Target center in *world* coordinates.
       *
       * Call once per frame with your player/target center in *world* coords.
       */
      FLINT_API void setTargetCenter(Vec2f center);

      /** Update logical view size (e.g. after window resize). */
      FLINT_API void setViewSize(Vec2f size);

      /** Update world bounds rectangle. */
      FLINT_API void setWorldSize(Vec2f size);

      /**
       * @brief Adjust smoothing factor (lerp) used by future `setTargetCenter`.
       *
       * @param smoothing 0 = no movement, 1 = instant snap (default 0.25f).
       */
      FLINT_API void update(float smoothing = 0.25f);

      /** Current view rectangle in *world* units. */
      FLINT_API FloatRect getViewRect() const;

      /** Center of the current view in *world* units. */
      FLINT_API Vec2f getCenter() const;

      /**
       * @brief Transform screen‑space point back to world‑space.
       *
       * @param sp     logical renderer pixel coords (after zoom).
       * @param screen logical size; unused but keeps API parity.
       */
      FLINT_API Vec2f screenToWorld(const Vec2f &sp, const Vec2i &screen) const;

      /** Set zoom (clamped to \>=0.01 to avoid division‑by‑zero). */
      FLINT_API void setZoom(float zoom);

      /** Current zoom factor. */
      FLINT_API float getZoom() const;

      /**
       * @brief Follow a target but clamp so that the *view* never leaves map.
       *
       * @param targetPos    target world pos (e.g. player centre).
       * @param bufferSize   view size in pixels (logical, not world units).
       * @param mapPixelSize world/map size in pixels.
       * @param smoothing    lerp factor applied this call (0..1).
       */
      FLINT_API void followClamped(const Vec2f &targetPos, const Vec2i &bufferSize,
                                   const Vec2i &mapPixelSize, float smoothing = 0.2f);

    private:
      float     m_x = 0.f;     /**< World-space X of view top-left. */
      float     m_y = 0.f;     /**< World-space Y of view top-left. */
      float     m_zoom = 1.f;  /**< Zoom factor: 1=1:1, >1 zoom in, <1 zoom out. */
      int       m_screenW = 0; /**< Logical screen width in pixels (pre-zoom). */
      int       m_screenH = 0; /**< Logical screen height in pixels (pre-zoom). */
      FloatRect m_bounds{};    /**< World rect camera is clamped to; w/h==0 disables. */
      float     m_lerp = 1.f;  /**< Follow smoothing [0,1]; 1 snap, smaller = smoother. */

      FloatRect m_viewRect{};

      void follow(float targetX, float targetY);
      void clampToBounds();
      void updateViewRect();
  };
}
