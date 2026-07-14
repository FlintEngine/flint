#include "flint/graphics/sprite.h"

#include "flint/graphics/build-matrix.h"
#include "flint/graphics/quad-vertex-buffer.h"
#include "flint/graphics/render-queue.h"
#include "flint/graphics/renderer.h"

#include <spdlog/spdlog.h>

#include <cstring>

namespace Flint {

  Sprite::Sprite(GPUTexture *texture)
    : m_texture(texture) {
    if (texture) {
      m_srcRect = {0, 0, static_cast<float>(texture->getWidth()),
                   static_cast<float>(texture->getHeight())};
      m_dstRect = {0.0f, 0.0f, m_srcRect.w, m_srcRect.h};
    }
  }

  void Sprite::prepareDraw(GPURenderer &renderer, SDL_GPURenderPass *renderPass) const {
    // renderer.getSpritePipeline().bind(renderPass);
    // auto                &quadBuffer = QuadVertexBuffer::getInstance();
    // SDL_GPUBufferBinding vbBinding = quadBuffer.getBinding();
    // SDL_BindGPUVertexBuffers(renderPass, 0, &vbBinding, 1);
  }

  void Sprite::draw(SDL_GPURenderPass *renderPass, SDL_GPUCommandBuffer *commandBuffer,
                    const FloatRect &cameraView) const {
    // if (!m_texture || !m_texture->getTexture()) {
    //   spdlog::error("Sprite::draw() called with null texture");
    //   return;
    // }
    // if (!getSampler()) {
    //   spdlog::error("Sprite::draw() called with null sampler");
    //   return;
    // }
    // if (!renderPass || !commandBuffer) {
    //   spdlog::error("Sprite::draw() called with null renderPass or commandBuffer");
    //   return;
    // }
    //
    // SDL_GPUTextureSamplerBinding binding = {};
    // binding.texture = m_texture->getTexture();
    // binding.sampler = getSampler();
    // SDL_BindGPUFragmentSamplers(renderPass, 0, &binding, 1);
    //
    // float model[16];
    // Vec2f scaledSize = {m_srcRect.w * m_scale.x, m_srcRect.h * m_scale.y};
    // buildModelMatrix(model, m_position, scaledSize, m_rotation, m_origin);
    //
    // SpritePushConstants push{};
    // std::memcpy(push.model, model, sizeof(model));
    // push.color[0] = m_color.r / 255.f;
    // push.color[1] = m_color.g / 255.f;
    // push.color[2] = m_color.b / 255.f;
    // push.color[3] = m_color.a / 255.f;
    //
    // float texWidth = static_cast<float>(m_texture->getWidth());
    // float texHeight = static_cast<float>(m_texture->getHeight());
    // push.uvOffset[0] = m_srcRect.x / texWidth;
    // push.uvOffset[1] = m_srcRect.y / texHeight;
    // push.uvScale[0] = m_srcRect.w / texWidth;
    // push.uvScale[1] = m_srcRect.h / texHeight;
    //
    // float left = cameraView.position.x;
    // float right = cameraView.position.x + cameraView.size.x;
    // float top = cameraView.position.y;
    // float bottom = cameraView.position.y + cameraView.size.y;
    // float near_ = -1.0f;
    // float far_ = 1.0f;
    //
    // float projection[16];
    // buildProjectionMatrix(projection, cameraView);
    // std::memcpy(push.projection, projection, sizeof(projection));
    //
    // SDL_PushGPUVertexUniformData(commandBuffer, 0, &push, sizeof(SpritePushConstants));
    // SDL_DrawGPUPrimitives(renderPass, 6, 1, 0, 0);
  }

  void Sprite::emit(RenderQueue &queue, const FloatRect &cameraView) const {
    if (!m_texture) {
      return;
    }
    const float texW = static_cast<float>(m_texture->getWidth());
    const float texH = static_cast<float>(m_texture->getHeight());

    const FloatRect srcUV{
        {m_srcRect.x / texW, m_srcRect.y / texH},
        {m_srcRect.w / texW, m_srcRect.h / texH}
    };

    const FloatRect dst{
        {m_dstRect.x - m_origin.x, m_dstRect.y - m_origin.y},
        {             m_dstRect.w,              m_dstRect.h}
    };

    queue.quad(m_texture, dst, srcUV, m_color, m_rotation, m_origin);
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
    m_dstRect.x = m_position.x;
    m_dstRect.y = m_position.y;
  }

  const SDL_FRect &Sprite::getSrcRect() const {
    return m_srcRect;
  }

  const SDL_FRect &Sprite::getDstRect() const {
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