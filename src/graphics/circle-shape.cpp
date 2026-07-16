#include "flint/graphics/circle-shape.h"

#include "flint/graphics/render-queue.h"
#include "flint/graphics/renderer.h"

namespace Flint {

  SDL_GPUTexture *CircleShape::s_defaultWhiteTexture = nullptr;
  SDL_GPUSampler *CircleShape::s_defaultSampler = nullptr;

  CircleShape::CircleShape(float radius, Color fill)
    : m_radius(radius) {
    m_fillColor = fill;
    m_origin = {radius, radius};
  }

  void CircleShape::setRadius(float r) {
    m_radius = r;
    m_origin = {m_radius, m_radius};
  }

  void CircleShape::setDefaultWhiteTexture(SDL_GPUTexture *texture, SDL_GPUSampler *sampler) {
    s_defaultWhiteTexture = texture;
    s_defaultSampler = sampler;
  }

  void CircleShape::emit(RenderQueue &queue) const {
    const Vec2f center = m_position + Vec2f{m_radius, m_radius};

    if (m_fillColor.a > 0) {
      queue.circle(m_gpuTexture, center, m_radius, m_fillColor, m_angle);
    }

    if (m_outlineThickness > 0.f && m_outlineColor.a > 0) {
      const float outer = m_radius + m_outlineThickness;
      queue.circle(nullptr, center, outer, m_outlineColor, 0.f, m_radius);
    }
  }
}