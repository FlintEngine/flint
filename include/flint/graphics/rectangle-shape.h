#pragma once
#include "flint/graphics/shape.h"
#include "flint/graphics/types/color.h"
#include "flint/math/types.h"

#include <SDL3/SDL_gpu.h>

namespace Flint {
  /**
   * @brief A 2-D axis-aligned rectangle rendered as a textured quad.
   *
   * Inherits position, fill/outline color, and outline thickness from Shape.
   * Supports an independent scale factor and shares a 1×1 white fallback
   * texture across all instances.
   */
  class RectangleShape : public Shape {
    public:
      RectangleShape() = default;
      /**
       * @brief Construct a rectangle with the given dimensions and fill color.
       *
       * @param size World-space width (x) and height (y).
       * @param fill Initial fill color (default: opaque white).
       */
      RectangleShape(Vec2f size, Color fill = {255, 255, 255, 255});

      /**
       * @brief Set the rectangle dimensions.
       *
       * @param newSize New width and height in world-space units.
       */
      void setSize(Vec2f newSize);

      /** @brief Return the current dimensions in world-space units. */
      Vec2f getSize() const {
        return m_size;
      }

      void draw(SDL_GPURenderPass *renderPass, SDL_GPUCommandBuffer *commandBuffer) const override;
      void draw(SDL_GPURenderPass *renderPass, SDL_GPUCommandBuffer *commandBuffer,
                const FloatRect &cameraView) const override;

      void emit(RenderQueue &queue, const FloatRect &cameraView) const override;

      void prepareDraw(GPURenderer &renderer, SDL_GPURenderPass *renderPass) const override;
      void emit(RenderQueue &queue) const override;

      /**
       * @brief Set the shared fallback white texture used by all RectangleShape instances.
       *
       * @param tex  1×1 white GPU texture.
       * @param samp Nearest-neighbor sampler.
       */
      static void setDefaultWhiteTexture(SDL_GPUTexture *tex, SDL_GPUSampler *samp);

      /** @brief Return the shared fallback white texture. */
      static SDL_GPUTexture *getDefaultWhiteTexture() {
        return s_defaultWhiteTexture;
      }

      /** @brief Return the shared fallback sampler. */
      static SDL_GPUSampler *getDefaultSampler() {
        return s_defaultSampler;
      }

      /**
       * @brief Apply a per-axis scale to the rendered quad.
       *
       * @param newScale Scale factors (1, 1 = original size).
       */
      void setScale(const Vec2f &newScale) {
        m_scale = newScale;
      }

    private:
      Vec2f m_size{0, 0};
      Vec2f m_origin{0, 0};
      Vec2f m_scale{1.f, 1.f};
      float m_rotation = 0.f;

      static SDL_GPUTexture *s_defaultWhiteTexture;
      static SDL_GPUSampler *s_defaultSampler;
  };

}