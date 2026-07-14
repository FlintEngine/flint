#pragma once

#include "flint/graphics/drawable.h"
#include "flint/graphics/gpu/gpu-texture.h"
#include "flint/graphics/types/color.h"
#include "flint/math/types.h"

#include <SDL3/SDL_gpu.h>

namespace Flint {

  /**
   * @brief Vertex push-constant block for the sprite pipeline.
   *
   * Packages the model and projection matrices, a tint color, and UV atlas
   * transform so a single sprite can sample a sub-region of a texture atlas.
   */
  struct SpritePushConstants {
      float model[16];      /**< 4×4 column-major model matrix. */
      float projection[16]; /**< 4×4 column-major projection matrix. */
      float color[4];       /**< RGBA tint in [0, 1]. */
      float uvOffset[2];    /**< U/V offset into the texture atlas. */
      float uvScale[2];     /**< U/V scale for the atlas sub-region. */
  };

  /**
   * @brief A 2-D textured quad that references a GPUTexture.
   *
   * Supports position, scale, rotation, a local origin pivot, an RGBA tint,
   * and a source rectangle for sprite-sheet animation.
   */
  class Sprite : public Drawable {
    public:
      /**
       * @brief Construct a Sprite backed by @p texture.
       *
       * @param texture Non-owning pointer to the GPU texture.  Must remain
       *                valid for the lifetime of this Sprite.
       */
      explicit Sprite(GPUTexture *texture);

      void draw(SDL_GPURenderPass *renderPass, SDL_GPUCommandBuffer *commandBuffer,
                const FloatRect &cameraView) const override;
      void prepareDraw(GPURenderer &renderer, SDL_GPURenderPass *renderPass) const override;

      void emit(RenderQueue &queue, const FloatRect &cameraView) const override;

      /**
       * @brief Set the source rectangle (sub-region) within the texture.
       *
       * @param rect Integer pixel rectangle in texture space.
       */
      void setTextureRect(const IntRect &rect);
      /**
       * @brief Set the world-space position of the sprite.
       *
       * @param pos New position (top-left before origin offset).
       */
      void setPosition(const Vec2f &pos);
      /**
       * @brief Set per-axis scale factors.
       *
       * @param scale Scale (1, 1) = original texture size.
       */
      void setScale(const Vec2f &scale);
      /**
       * @brief Set the local pivot point used for rotation and positioning.
       *
       * @param origin Pivot in local (object) space.
       */
      void setOrigin(const Vec2f &origin);
      /**
       * @brief Set the rotation angle.
       *
       * @param rotation Angle in radians (counter-clockwise).
       */
      void setRotation(float rotation);
      /**
       * @brief Set the RGBA tint color multiplied against the texture.
       *
       * @param color Tint color (white = no tint).
       */
      void setColor(const Color &color);
      /**
       * @brief Translate the sprite by @p offset.
       *
       * @param offset World-space delta to add to the current position.
       */
      void move(const Vec2f &offset);
      /** @brief Return the current source rectangle in texture space. */
      const SDL_FRect &getSrcRect() const;
      /** @brief Return the current destination rectangle in world space. */
      const SDL_FRect &getDstRect() const;
      /** @brief Return the current world-space position. */
      const Vec2f &getPosition() const;
      /** @brief Return the current scale factors. */
      const Vec2f &getScale() const;
      /** @brief Return the current rotation angle in radians. */
      float getRotation() const;
      /** @brief Return the current local pivot point. */
      const Vec2f &getOrigin() const;
      /** @brief Return the current tint color. */
      const Color &getColor() const;

    private:
      GPUTexture *m_texture = nullptr;
      SDL_FRect   m_srcRect = {0, 0, 0, 0};
      SDL_FRect   m_dstRect = {0, 0, 0, 0};
      Vec2f       m_position = {0, 0};
      Vec2f       m_scale = {1, 1};
      float       m_rotation = 0.0f;
      Vec2f       m_origin = {0, 0};
      Color       m_color = {255, 255, 255, 255};
  };

}