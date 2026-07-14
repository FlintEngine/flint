#include "flint/graphics/rectangle-shape.h"

#include "flint/graphics/build-matrix.h"
#include "flint/graphics/quad-vertex-buffer.h"
#include "flint/graphics/render-queue.h"
#include "flint/graphics/renderer.h"

#include <spdlog/spdlog.h>

#include <cstring>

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

  void RectangleShape::prepareDraw(GPURenderer &renderer, SDL_GPURenderPass *renderPass) const {
    renderer.getShapePipeline().bind(renderPass);
    auto                &quadBuffer = QuadVertexBuffer::getInstance();
    SDL_GPUBufferBinding vbBinding = quadBuffer.getBinding();
    SDL_BindGPUVertexBuffers(renderPass, 0, &vbBinding, 1);
  }

  void RectangleShape::draw(SDL_GPURenderPass    *renderPass,
                            SDL_GPUCommandBuffer *commandBuffer) const {
    FloatRect defaultView = {
        {  0.0f,   0.0f},
        {320.0f, 180.0f}
    };
    draw(renderPass, commandBuffer, defaultView);
  }

  void RectangleShape::draw(SDL_GPURenderPass *renderPass, SDL_GPUCommandBuffer *commandBuffer,
                            const FloatRect &cameraView) const {
    struct RectPush {
        float model[16];
        float projection[16];
        float color[4];
        float radius;
        float padding[3];
    } push{};

    float left = cameraView.position.x;
    float right = cameraView.position.x + cameraView.size.x;
    float top = cameraView.position.y;
    float bottom = cameraView.position.y + cameraView.size.y;
    float near_ = -1.0f;
    float far_ = 1.0f;

    float projection[16];
    buildProjectionMatrix(projection, cameraView);
    std::memcpy(push.projection, projection, sizeof(projection));
    push.radius = 0.0f;
    push.padding[0] = 0.0f;
    push.padding[1] = 0.0f;
    push.padding[2] = 0.0f;

    SDL_GPUTextureSamplerBinding binding = {};
    if (m_gpuTexture && m_gpuTexture->getTexture() && getSampler()) {
      binding.texture = m_gpuTexture->getTexture();
      binding.sampler = getSampler();
    } else if (s_defaultWhiteTexture && s_defaultSampler) {
      binding.texture = s_defaultWhiteTexture;
      binding.sampler = s_defaultSampler;
    } else {
      spdlog::warn("RectangleShape: No texture or default texture available");
    }
    if (binding.texture && binding.sampler) {
      SDL_BindGPUFragmentSamplers(renderPass, 0, &binding, 1);
    }

    Vec2f scaledSize = m_size * m_scale;

    if (m_outlineThickness > 0.f && m_outlineColor.a > 0) {
      push.color[0] = m_outlineColor.r / 255.f;
      push.color[1] = m_outlineColor.g / 255.f;
      push.color[2] = m_outlineColor.b / 255.f;
      push.color[3] = m_outlineColor.a / 255.f;

      Vec2f topPos = m_position - Vec2f(m_outlineThickness, m_outlineThickness);
      auto  topSize = Vec2f(scaledSize.x + m_outlineThickness * 2.f, m_outlineThickness);
      buildModelMatrix(push.model, topPos, topSize, m_rotation, m_origin);
      SDL_PushGPUVertexUniformData(commandBuffer, 0, &push, sizeof(RectPush));
      SDL_DrawGPUPrimitives(renderPass, 6, 1, 0, 0);

      Vec2f bottomPos = m_position + Vec2f(-m_outlineThickness, scaledSize.y);
      auto  bottomSize = Vec2f(scaledSize.x + m_outlineThickness * 2.f, m_outlineThickness);
      buildModelMatrix(push.model, bottomPos, bottomSize, m_rotation, m_origin);
      SDL_PushGPUVertexUniformData(commandBuffer, 0, &push, sizeof(RectPush));
      SDL_DrawGPUPrimitives(renderPass, 6, 1, 0, 0);

      Vec2f leftPos = m_position - Vec2f(m_outlineThickness, 0.f);
      auto  leftSize = Vec2f(m_outlineThickness, scaledSize.y);
      buildModelMatrix(push.model, leftPos, leftSize, m_rotation, m_origin);
      SDL_PushGPUVertexUniformData(commandBuffer, 0, &push, sizeof(RectPush));
      SDL_DrawGPUPrimitives(renderPass, 6, 1, 0, 0);

      Vec2f rightPos = m_position + Vec2f(scaledSize.x, 0.f);
      auto  rightSize = Vec2f(m_outlineThickness, scaledSize.y);
      buildModelMatrix(push.model, rightPos, rightSize, m_rotation, m_origin);
      SDL_PushGPUVertexUniformData(commandBuffer, 0, &push, sizeof(RectPush));
      SDL_DrawGPUPrimitives(renderPass, 6, 1, 0, 0);
    }

    if (m_fillColor.a > 0) {
      buildModelMatrix(push.model, m_position, scaledSize, m_rotation, m_origin);

      push.color[0] = m_fillColor.r / 255.f;
      push.color[1] = m_fillColor.g / 255.f;
      push.color[2] = m_fillColor.b / 255.f;
      push.color[3] = m_fillColor.a / 255.f;

      SDL_PushGPUVertexUniformData(commandBuffer, 0, &push, sizeof(RectPush));
      SDL_DrawGPUPrimitives(renderPass, 6, 1, 0, 0);
    }
  }

  void RectangleShape::emit(RenderQueue &queue, const FloatRect &cameraView) const {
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