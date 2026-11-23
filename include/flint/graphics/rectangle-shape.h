// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/core/api.h"
#include "flint/graphics/shape.h"
#include "flint/graphics/types/color.h"
#include "flint/math/types.h"

#include <algorithm>
#include <cmath>

namespace Flint {

  /**
   * @brief A 2D axis-aligned rectangle rendered as a textured quad.
   *
   * Inherits position, fill/outline color, and outline thickness from Shape.
   * Supports independent scaling, rotation, and origin pivot offset.
   */
  class RectangleShape : public Shape {
    public:
      RectangleShape() = default;

      /**
       * @brief Construct a rectangle with the given dimensions and fill color.
       *
       * @param size World-space width (x) and height (y).
       * @param fill Initial fill color (default: opaque white).
       */
      FLINT_API RectangleShape(Vec2f size, Color fill = {255, 255, 255, 255});

      /**
       * @brief Set the rectangle dimensions.
       *
       * @param newSize New width and height in world-space units.
       */
      FLINT_API void setSize(Vec2f newSize);

      /**
       * @brief Set the local pivot point used for rotation and positioning.
       *
       * @param newOrigin Pivot offset in local object space.
       */
      void setOrigin(Vec2f newOrigin) {
        m_origin = newOrigin;
      }

      /**
       * @brief Apply a per-axis scale factor.
       *
       * @param newScale Scale factors (1.0, 1.0 = original size).
       */
      void setScale(Vec2f newScale) {
        m_scale = newScale;
      }

      /**
       * @brief Set the rotation angle.
       *
       * @param newRotation Angle in radians (clockwise).
       */
      void setRotation(float newRotation) {
        m_rotation = newRotation;
      }

      /** @brief Get the current dimensions in world-space units. */
      [[nodiscard]] Vec2f getSize() const {
        return m_size;
      }

      /** @brief Get the current local origin pivot point. */
      [[nodiscard]] const Vec2f &getOrigin() const {
        return m_origin;
      }

      /** @brief Get the current scale factors. */
      [[nodiscard]] const Vec2f &getScale() const {
        return m_scale;
      }

      /** @brief Get the current rotation angle in radians. */
      [[nodiscard]] float getRotation() const {
        return m_rotation;
      }

      /**
       * @brief Get the axis-aligned bounding box of the rectangle in world space.
       * @return FloatRect World-space AABB.
       */
      [[nodiscard]] FloatRect getGlobalBounds() const override {
        const Vec2f scaledSize{m_size.x * m_scale.x, m_size.y * m_scale.y};
        const Vec2f scaledOrigin{m_origin.x * m_scale.x, m_origin.y * m_scale.y};
        const Vec2f topLeft = m_position - scaledOrigin;

        if (m_rotation == 0.f) {
          return FloatRect(topLeft, scaledSize);
        }

        const float c = std::cos(m_rotation);
        const float s = std::sin(m_rotation);

        const auto rotate = [&](const Vec2f &point) {
          const Vec2f local = point - m_position;

          return Vec2f{m_position.x + local.x * c - local.y * s,
                       m_position.y + local.x * s + local.y * c};
        };

        const Vec2f p0 = rotate(topLeft);
        const Vec2f p1 = rotate({topLeft.x + scaledSize.x, topLeft.y});
        const Vec2f p2 = rotate({topLeft.x + scaledSize.x, topLeft.y + scaledSize.y});
        const Vec2f p3 = rotate({topLeft.x, topLeft.y + scaledSize.y});

        const float minX = std::min({p0.x, p1.x, p2.x, p3.x});
        const float minY = std::min({p0.y, p1.y, p2.y, p3.y});
        const float maxX = std::max({p0.x, p1.x, p2.x, p3.x});
        const float maxY = std::max({p0.y, p1.y, p2.y, p3.y});

        return FloatRect({minX, minY}, {maxX - minX, maxY - minY});
      }

      /**
       * @copydoc Drawable::emit
       */
      FLINT_API void emit(RenderQueue &queue) const override;

    private:
      Vec2f m_size{0.f, 0.f};
      Vec2f m_origin{0.f, 0.f};
      Vec2f m_scale{1.f, 1.f};
      float m_rotation = 0.f;
  };

}
