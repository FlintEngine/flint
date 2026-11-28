// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once
#include "flint/core/api.h"
#include "flint/graphics/shape.h"
#include "flint/graphics/types/color.h"
#include "flint/math/types.h"

namespace Flint {

  /**
   * @brief A 2D circle rendered as a textured quad with a circle SDF shader.
   *
   * Inherits fill, outline, and position properties from Shape. Radius, rotation,
   * and a local origin pivot are added on top.
   */
  class CircleShape : public Shape {
    public:
      CircleShape() = default;
      /**
       * @brief Construct a circle with the given radius and fill color.
       *
       * @param radius Circle radius in world-space units.
       * @param fill   Initial fill color (default: opaque white).
       */
      FLINT_API CircleShape(float radius, Color fill = {255, 255, 255, 255});

      /**
       * @brief Set the circle radius.
       *
       * @param radius New radius in world-space units.
       */
      FLINT_API void setRadius(float radius);

      /**
       * @brief Set the local pivot point used as the rotation and positioning origin.
       *
       * @param newOrigin Pivot offset in the local object space.
       */
      void setOrigin(Vec2f newOrigin) {
        m_origin = newOrigin;
      }

      /**
       * @brief Translate the circle by @p delta.
       *
       * @param delta World-space offset to add to the current position.
       */
      void move(Vec2f delta) {
        m_position.x += delta.x;
        m_position.y += delta.y;
      }

      /**
       * @brief Set the rotation angle.
       *
       * @param newAngle Angle in radians.
       */
      void setAngle(float newAngle) {
        m_angle = newAngle;
      }

      /** @brief Get the current radius in world-space units. */
      [[nodiscard]] float getRadius() const {
        return m_radius;
      }

      /** @brief Get the local origin pivot point. */
      [[nodiscard]] const Vec2f &getOrigin() const {
        return m_origin;
      }

      /** @brief Return the current rotation angle in radians. */
      [[nodiscard]] float getAngle() const {
        return m_angle;
      }

      /**
       * @brief Get the axis-aligned bounding box of the circle in world space.
       * @return FloatRect Bounds including radius and outline thickness.
       */
      [[nodiscard]] FloatRect getGlobalBounds() const override {
        return FloatRect(m_position - m_origin, {2.0f * m_radius, 2.0f * m_radius});
      }

      /**
       * @copydoc Drawable::emit
       */
      FLINT_API void emit(RenderQueue &queue) const override;

    private:
      float m_radius = 0;
      float m_angle = 0;
      Vec2f m_origin{0.f, 0.f};
  };

}
