#pragma once

#include "flint/graphics/shape.h"
#include "flint/graphics/types/color.h"
#include "flint/math/types.h"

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
      RectangleShape(Vec2f size, Color fill = {255, 255, 255, 255});

      /**
       * @brief Set the rectangle dimensions.
       *
       * @param newSize New width and height in world-space units.
       */
      void setSize(Vec2f newSize);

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
        return FloatRect(m_position - m_origin, scaledSize);
      }

      /**
       * @copydoc Drawable::emit
       */
      void emit(RenderQueue &queue) const override;

    private:
      Vec2f m_size{0.f, 0.f};
      Vec2f m_origin{0.f, 0.f};
      Vec2f m_scale{1.f, 1.f};
      float m_rotation = 0.f;
  };

}