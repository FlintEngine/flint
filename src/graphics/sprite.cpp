// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/graphics/sprite.h"

#include "flint/graphics/render-queue.h"
#include "flint/graphics/renderer.h"

#include <cmath>

namespace Flint {

  Sprite::Sprite(GPUTexture *texture) {
    setGPUTexture(texture);
    if (texture) {
      const float w = static_cast<float>(texture->getWidth());
      const float h = static_cast<float>(texture->getHeight());
      m_srcRect = {
          {0.0f, 0.0f},
          {   w,    h}
      };
      m_dstRect = {
          {0.0f, 0.0f},
          {   w,    h}
      };
    }
  }

  void Sprite::emit(RenderQueue &queue) const {
    GPUTexture *texture = getGPUTexture();
    if (!texture) {
      return;
    }

    const float texW = static_cast<float>(texture->getWidth());
    const float texH = static_cast<float>(texture->getHeight());

    if (texW <= 0.0f || texH <= 0.0f) {
      return;
    }

    FloatRect srcUV{
        {m_srcRect.position.x / texW, m_srcRect.position.y / texH},
        {    m_srcRect.size.x / texW,     m_srcRect.size.y / texH}
    };

    if (m_scale.x < 0.0f) {
      srcUV.position.x += srcUV.size.x;
      srcUV.size.x = -srcUV.size.x;
    }
    if (m_scale.y < 0.0f) {
      srcUV.position.y += srcUV.size.y;
      srcUV.size.y = -srcUV.size.y;
    }

    const Vec2f scaledOrigin{m_origin.x * std::abs(m_scale.x), m_origin.y * std::abs(m_scale.y)};

    const FloatRect dst{
        { m_dstRect.position.x - scaledOrigin.x,  m_dstRect.position.y - scaledOrigin.y},
        {std::abs(m_srcRect.size.x * m_scale.x), std::abs(m_srcRect.size.y * m_scale.y)}
    };

    queue.quad(texture, dst, srcUV, m_color, m_rotation, scaledOrigin);
  }

  void Sprite::setTextureRect(const IntRect &rect) {
    m_srcRect = {
        {static_cast<float>(rect.position.x), static_cast<float>(rect.position.y)},
        {    static_cast<float>(rect.size.x),     static_cast<float>(rect.size.y)}
    };
    m_dstRect.size = {m_srcRect.size.x * m_scale.x, m_srcRect.size.y * m_scale.y};
  }

  void Sprite::setPosition(const Vec2f &pos) {
    m_position = pos;
    m_dstRect.position = pos;
  }

  void Sprite::setScale(const Vec2f &scale) {
    m_scale = scale;
    m_dstRect.size = {m_srcRect.size.x * scale.x, m_srcRect.size.y * scale.y};
  }

  void Sprite::setOrigin(const Vec2f &origin) {
    m_origin = origin;
  }

  void Sprite::setRotation(float rotation) {
    m_rotation = rotation;
  }

  void Sprite::setColor(const Color &color) {
    m_color = color;
  }

  void Sprite::move(const Vec2f &offset) {
    m_position.x += offset.x;
    m_position.y += offset.y;
    m_dstRect.position.x = m_position.x;
    m_dstRect.position.y = m_position.y;
  }

  const FloatRect &Sprite::getSrcRect() const {
    return m_srcRect;
  }

  const FloatRect &Sprite::getDstRect() const {
    return m_dstRect;
  }

  const Vec2f &Sprite::getPosition() const {
    return m_position;
  }

  const Vec2f &Sprite::getScale() const {
    return m_scale;
  }

  float Sprite::getRotation() const {
    return m_rotation;
  }

  const Vec2f &Sprite::getOrigin() const {
    return m_origin;
  }

  const Color &Sprite::getColor() const {
    return m_color;
  }

}