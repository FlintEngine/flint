#pragma once
#include "flint/graphics/shape.h"
#include "flint/graphics/types/color.h"
#include "flint/math/types.h"

#include <SDL3/SDL_gpu.h>

namespace Flint {

  /**
   * @brief A 2-D circle rendered as a textured quad with a circle SDF shader.
   *
   * Inherits fill/outline/position properties from Shape. Radius, rotation,
   * and a local origin pivot are added on top. A shared 1×1 white fallback
   * texture is used when no custom texture is bound.
   */
  class CircleShape : public Shape {
    public:
      CircleShape() = default;
      /**
       * @brief Construct a circle with the given radius and fill color.
       *
       * @param radius Circle radius in world-space units.
       * @param fill   Initial fill color (default: opaque white).
       */
      CircleShape(float radius, Color fill = {255, 255, 255, 255});

      /**
       * @brief Set the circle radius.
       *
       * @param radius New radius in world-space units.
       */
      void setRadius(float radius);

      /** @brief Return the current radius in world-space units. */
      float getRadius() const {
        return m_radius;
      }

      /** @brief Return the current rotation angle in radians. */
      float getAngle() {
        return m_angle;
      }

      void draw(SDL_GPURenderPass *renderPass, SDL_GPUCommandBuffer *commandBuffer,
                const FloatRect &cameraView) const override;
      void draw(SDL_GPURenderPass *renderPass, SDL_GPUCommandBuffer *commandBuffer) const override;

      void prepareDraw(GPURenderer &renderer, SDL_GPURenderPass *renderPass) const override;

      /**
       * @brief Set the local pivot point used as the rotation origin.
       *
       * @param newOrigin Pivot in local (object) space.
       */
      void setOrigin(Vec2f newOrigin) {
        m_origin = newOrigin;
      }

      /**
       * @brief Translate the circle by @p delta.
       *
       * @param delta World-space offset to add to the current position.
       */
      void move(Vec2f delta) {
        m_position.x += delta.x;
        m_position.y += delta.y;
      }

      /**
       * @brief Set the rotation angle.
       *
       * @param newAngle Angle in radians (counter-clockwise).
       */
      void setAngle(float newAngle) {
        m_angle = newAngle;
      }

      /**
       * @brief Return the axis-aligned bounding box of the circle in world space.
       */
      FloatRect getGlobalBounds() const override {
        return FloatRect({m_position.x, m_position.y}, {2 * m_radius, 2 * m_radius});
      }

      /**
       * @brief Set the shared fallback white texture used by all CircleShape instances.
       *
       * @param texture 1×1 white GPU texture.
       * @param sampler    Nearest-neighbor sampler.
       */
      static void setDefaultWhiteTexture(SDL_GPUTexture *texture, SDL_GPUSampler *sampler);

      /** @brief Return the shared fallback white texture. */
      static SDL_GPUTexture *getDefaultWhiteTexture() {
        return s_defaultWhiteTexture;
      }

      /** @brief Return the shared fallback sampler. */
      static SDL_GPUSampler *getDefaultSampler() {
        return s_defaultSampler;
      }

      void emit(RenderQueue &queue, const FloatRect &cameraView) const override;

    private:
      float m_radius = 0;
      float m_angle = 0;
      Vec2f m_origin{0.f, 0.f};

      static SDL_GPUTexture *s_defaultWhiteTexture;
      static SDL_GPUSampler *s_defaultSampler;
  };

}