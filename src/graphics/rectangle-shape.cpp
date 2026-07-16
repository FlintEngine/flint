#include "flint/graphics/rectangle-shape.h"

#include "flint/graphics/render-queue.h"

namespace Flint {

  SDL_GPUTexture *RectangleShape::s_defaultWhiteTexture = nullptr;
  SDL_GPUSampler *RectangleShape::s_defaultSampler = nullptr;

  RectangleShape::RectangleShape(Vec2f size, Color fill) {
    m_size = size;
    m_fillColor = fill;
  }

  void RectangleShape::setSize(Vec2f newSize) {
    m_size = newSize;
    m_scale = {1.f, 1.f};
  }

  void RectangleShape::setDefaultWhiteTexture(SDL_GPUTexture *tex, SDL_GPUSampler *samp) {
    s_defaultWhiteTexture = tex;
    s_defaultSampler = samp;
  }

  void RectangleShape::emit(RenderQueue &queue) const {
    const Vec2f     size{m_size.x * m_scale.x, m_size.y * m_scale.y};
    const FloatRect body{
        {m_position.x, m_position.y},
        {      size.x,       size.y}
    };

    if (m_fillColor.a > 0) {
      queue.solidQuad(body, m_fillColor, m_rotation, m_origin);
    }

    if (m_outlineThickness > 0.f && m_outlineColor.a > 0) {
      const float t = m_outlineThickness;
      queue.solidQuad(
          {
              {body.position.x - t, body.position.y - t},
              {     size.x + 2 * t,                   t}
      },
          m_outlineColor);
      queue.solidQuad(
          {
              {body.position.x - t, body.position.y + size.y},
              {     size.x + 2 * t,                        t}
      },
          m_outlineColor);
      queue.solidQuad(
          {
              {body.position.x - t, body.position.y},
              {                  t,          size.y}
      },
          m_outlineColor);
      queue.solidQuad(
          {
              {body.position.x + size.x, body.position.y},
              {                       t,          size.y}
      },
          m_outlineColor);
    }
  }
}