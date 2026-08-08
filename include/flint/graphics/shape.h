// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once
#include "flint/graphics/drawable.h"
#include "flint/graphics/texture.h"
#include "flint/graphics/types/color.h"
#include "flint/math/types.h"

namespace Flint {
  class Texture;

  /**
   * @brief Abstract base class for 2-D geometric shapes.
   *
   * Extends Drawable with position, fill color, outline color, and outline
   * thickness.  Concrete shapes (CircleShape, RectangleShape, etc.) implement
   * the draw() overloads and override getGlobalBounds() to return their
   * axis-aligned bounding rectangle in world space.
   */
  class Shape : public Drawable {
    public:
      ~Shape() override = default;

      /**
       * @brief Set the world-space position of the shape.
       *
       * @param newPosition New position (top-left corner or center, depending on the shape).
       */
      virtual void setPosition(Vec2f newPosition) {
        m_position = newPosition;
      }

      /**
       * @brief Set the fill (interior) color.
       *
       * @param color RGBA fill color.
       */
      virtual void setFillColor(Color color) {
        m_fillColor = color;
      }

      /**
       * @brief Set the outline (stroke) color.
       *
       * @param color RGBA outline color.
       */
      virtual void setOutlineColor(Color color) {
        m_outlineColor = color;
      }

      /**
       * @brief Set the outline stroke thickness in pixels.
       *
       * @param thickness Thickness in pixels (0 = no outline).
       */
      virtual void setOutlineThickness(float thickness) {
        m_outlineThickness = thickness;
      }

      /** @brief Return the current world-space position. */
      virtual Vec2f getPosition() const {
        return m_position;
      }

      /** @brief Return the current fill color. */
      virtual Color getFillColor() const {
        return m_fillColor;
      }

      /** @brief Return the current outline color. */
      virtual Color getOutlineColor() const {
        return m_outlineColor;
      }

      /** @brief Return the current outline thickness in pixels. */
      virtual float getOutlineThickness() const {
        return m_outlineThickness;
      }

      /**
       * @brief Return the axis-aligned bounding rectangle in world space.
       *
       * The base implementation returns a rect sized to the associated Texture
       * (if any) at the current position.  Subclasses should override this with
       * geometry-specific bounds.
       *
       * @return World-space AABB as a FloatRect.
       */
      virtual FloatRect getGlobalBounds() const {
        return FloatRect({m_position.x, m_position.y},
                         {static_cast<float>(m_texture ? m_texture->getWidth() : 0),
                          static_cast<float>(m_texture ? m_texture->getHeight() : 0)});
      }

    protected:
      Vec2f m_position{0, 0};
      Color m_fillColor{255, 255, 255, 255};
      Color m_outlineColor{0, 0, 0, 0};
      float m_outlineThickness{0.f};

    private:
      Texture *m_texture = nullptr;
  };
}