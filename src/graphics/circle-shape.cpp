// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/graphics/circle-shape.h"

#include "flint/graphics/render-queue.h"
#include "flint/graphics/renderer.h"

namespace Flint {

  CircleShape::CircleShape(float radius, Color fill)
    : m_radius(radius) {
    m_fillColor = fill;
    m_origin = {radius, radius};
  }

  void CircleShape::setRadius(float r) {
    m_radius = r;
    m_origin = {m_radius, m_radius};
  }

  void CircleShape::emit(RenderQueue &queue) const {
    if (m_radius <= 0.0f) {
      return;
    }
    const Vec2f center = m_position + Vec2f{m_radius, m_radius} - m_origin;

    if (m_fillColor.a > 0) {
      queue.circle(m_gpuTexture, center, m_radius, m_fillColor, m_angle);
    }

    if (m_outlineThickness > 0.f && m_outlineColor.a > 0) {
      const float outerRadius = m_radius + m_outlineThickness;
      queue.circle(nullptr, center, outerRadius, m_outlineColor, 0.f, m_radius);
    }
  }
}