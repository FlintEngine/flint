#pragma once
#include "types/primitive-types.h"

#include "flint/math/types.h"

#include <span>

namespace Flint {
  struct Color;
  class GPUTexture;
  class GPURenderer;

  using CustomDrawFn =
      std::function<void(SDL_GPURenderPass *, SDL_GPUCommandBuffer *, const FloatRect &cameraView)>;

  class RenderQueue {
    public:
      explicit RenderQueue(GPURenderer &renderer)
        : m_renderer(renderer) {
      }

      void quad(GPUTexture *texture, const FloatRect &dst, const FloatRect &srcUV, Color tint,
                float rotation = 0.f, Vec2f origin = {0.f, 0.f});
      void solidQuad(const FloatRect &dst, Color tint, float rotation = 0.f,
                     Vec2f origin = {0.f, 0.f});
      void circle(Vec2f center, float radius, Color tint);
      void lines(std::span<const Vertex> verts, PrimitiveType);

      void custom(CustomDrawFn fn);

      void finish();

    private:
      GPURenderer &m_renderer;
  };
}