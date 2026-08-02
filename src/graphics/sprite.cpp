#include "flint/graphics/sprite.h"

#include "flint/graphics/render-queue.h"
#include "flint/graphics/renderer.h"

namespace Flint {

  Sprite::Sprite(GPUTexture *texture) {
    setGPUTexture(texture);
    if (texture) {
      m_srcRect = {0, 0, static_cast<float>(texture->getWidth()),
                   static_cast<float>(texture->getHeight())};
      m_dstRect = {0.0f, 0.0f, m_srcRect.w, m_srcRect.h};
    }
  }

  void Sprite::emit(RenderQueue &queue) const {
    GPUTexture *texture = getGPUTexture();
    if (!texture) {
      return;
    }

    const float texW = static_cast<float>(texture->getWidth());
    const float texH = static_cast<float>(texture->getHeight());

    const FloatRect srcUV{
        {m_srcRect.x / texW, m_srcRect.y / texH},
        {m_srcRect.w / texW, m_srcRect.h / texH}
    };

    const FloatRect dst{
        {m_dstRect.x - m_origin.x, m_dstRect.y - m_origin.y},
        {             m_dstRect.w,              m_dstRect.h}
    };

    queue.quad(texture, dst, srcUV, m_color, m_rotation, m_origin);
  }

  void Sprite::setTextureRect(const IntRect &rect) {
    m_srcRect = {static_cast<float>(rect.position.x), static_cast<float>(rect.position.y),
                 static_cast<float>(rect.size.x), static_cast<float>(rect.size.y)};
  }

  void Sprite::setPosition(const Vec2f &pos) {
    m_position = pos;
    m_dstRect.x = pos.x;
    m_dstRect.y = pos.y;
  }

  void Sprite::setScale(const Vec2f &scale) {
    m_scale = scale;
    m_dstRect.w = m_srcRect.w * scale.x;
    m_dstRect.h = m_srcRect.h * scale.y;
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