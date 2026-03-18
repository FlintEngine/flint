#include "flint/graphics/circle-shape.h"

#include "flint/graphics/build-matrix.h"
#include "flint/graphics/quad-vertex-buffer.h"
#include "flint/graphics/renderer.h"

#include <cmath>
#include <cstring>
#include <numbers>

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

  void CircleShape::prepareDraw(GPURenderer &renderer, SDL_GPURenderPass *renderPass) const {
    renderer.getShapePipeline().bind(renderPass);
    auto                &quadBuffer = QuadVertexBuffer::getInstance();
    SDL_GPUBufferBinding vbBinding = quadBuffer.getBinding();
    SDL_BindGPUVertexBuffers(renderPass, 0, &vbBinding, 1);
  }

  void CircleShape::draw(SDL_GPURenderPass *renderPass, SDL_GPUCommandBuffer *commandBuffer) const {
    FloatRect defaultView = {
        {  0.0f,   0.0f},
        {320.0f, 180.0f}
    };
    draw(renderPass, commandBuffer, defaultView);
  }

  void CircleShape::draw(SDL_GPURenderPass *renderPass, SDL_GPUCommandBuffer *commandBuffer,
                         const FloatRect &cameraView) const {
    struct CirclePush {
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

    float projection[16] = {2.0f / (right - left),
                            0.0f,
                            0.0f,
                            0.0f,
                            0.0f,
                            2.0f / (top - bottom),
                            0.0f,
                            0.0f,
                            0.0f,
                            0.0f,
                            -2.0f / (far_ - near_),
                            0.0f,
                            -(right + left) / (right - left),
                            -(top + bottom) / (top - bottom),
                            -(far_ + near_) / (far_ - near_),
                            1.0f};
    std::memcpy(push.projection, projection, sizeof(projection));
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
    }
    if (binding.texture && binding.sampler) {
      SDL_BindGPUFragmentSamplers(renderPass, 0, &binding, 1);
    }

    Vec2f center = m_position + Vec2f(m_radius, m_radius);

    if (m_outlineThickness > 0.f && m_outlineColor.a > 0) {
      push.color[0] = m_outlineColor.r / 255.f;
      push.color[1] = m_outlineColor.g / 255.f;
      push.color[2] = m_outlineColor.b / 255.f;
      push.color[3] = m_outlineColor.a / 255.f;

      const int   numSegments = 32;
      const float angleStep = (2.0f * std::numbers::pi_v<float>) / numSegments;
      float       midRadius = m_radius + m_outlineThickness * 0.5f;

      for (int i = 0; i < numSegments; ++i) {
        float angle1 = i * angleStep;
        float angle2 = (i + 1) * angleStep;

        float x1 = center.x + std::cos(angle1) * midRadius;
        float y1 = center.y + std::sin(angle1) * midRadius;
        float x2 = center.x + std::cos(angle2) * midRadius;
        float y2 = center.y + std::sin(angle2) * midRadius;
        float dx = x2 - x1;
        float dy = y2 - y1;
        float segmentLength = std::sqrt(dx * dx + dy * dy);
        float segmentAngle = std::atan2(dy, dx);

        auto segmentPos = Vec2f(x1, y1 - m_outlineThickness * 0.5f);
        auto segmentSize = Vec2f(segmentLength, m_outlineThickness);

        buildModelMatrix(push.model, segmentPos, segmentSize, segmentAngle, Vec2f(0, 0));
        push.radius = 0.0f;

        SDL_PushGPUVertexUniformData(commandBuffer, 0, &push, sizeof(CirclePush));
        SDL_DrawGPUPrimitives(renderPass, 6, 1, 0, 0);
      }
    }

    if (m_fillColor.a > 0) {
      float diameter = m_radius * 2.0f;
      buildModelMatrix(push.model, m_position, {diameter, diameter}, m_angle, m_origin);

      push.color[0] = m_fillColor.r / 255.f;
      push.color[1] = m_fillColor.g / 255.f;
      push.color[2] = m_fillColor.b / 255.f;
      push.color[3] = m_fillColor.a / 255.f;
      push.radius = m_radius;

      SDL_PushGPUVertexUniformData(commandBuffer, 0, &push, sizeof(CirclePush));
      SDL_DrawGPUPrimitives(renderPass, 6, 1, 0, 0);
    }
  }

}