// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/graphics/rectangle-shape.h"

#include "flint/graphics/render-queue.h"

namespace Flint {

  RectangleShape::RectangleShape(Vec2f size, Color fill)
    : m_size(size) {
    m_fillColor = fill;
  }

  void RectangleShape::setSize(Vec2f newSize) {
    m_size = newSize;
  }

  void RectangleShape::emit(RenderQueue &queue) const {
    const Vec2f scaledSize{m_size.x * m_scale.x, m_size.y * m_scale.y};

    const Vec2f     scaledOrigin{m_origin.x * m_scale.x, m_origin.y * m_scale.y};
    const FloatRect body{
        {m_position.x - scaledOrigin.x, m_position.y - scaledOrigin.y},
        {                 scaledSize.x,                  scaledSize.y}
    };

    if (m_fillColor.a > 0) {
      queue.solidQuad(body, m_fillColor, m_rotation, scaledOrigin);
    }

    if (m_outlineThickness > 0.f && m_outlineColor.a > 0) {
      const float t = m_outlineThickness;

      auto emitOutline = [&](const FloatRect &rect) {
        const Vec2f origin{m_position.x - rect.position.x, m_position.y - rect.position.y};

        queue.solidQuad(rect, m_outlineColor, m_rotation, origin);
      };

      // Top
      emitOutline({
          {   body.position.x - t, body.position.y - t},
          {scaledSize.x + 2.f * t,                   t}
      });

      // Bottom
      emitOutline({
          {   body.position.x - t, body.position.y + scaledSize.y},
          {scaledSize.x + 2.f * t,                              t}
      });

      // Left
      emitOutline({
          {body.position.x - t, body.position.y},
          {                  t,    scaledSize.y}
      });

      // Right
      emitOutline({
          {body.position.x + scaledSize.x, body.position.y},
          {                             t,    scaledSize.y}
      });
    }
  }
}