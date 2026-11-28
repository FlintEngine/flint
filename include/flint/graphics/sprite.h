// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/core/api.h"
#include "flint/graphics/drawable.h"
#include "flint/graphics/gpu/gpu-texture.h"
#include "flint/graphics/types/color.h"
#include "flint/math/types.h"

namespace Flint {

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
      FLINT_API explicit Sprite(GPUTexture *texture);

      /**
       * @copydoc Drawable::emit
       */
      FLINT_API void emit(RenderQueue &queue) const override;

      /**
       * @brief Set the source rectangle (sub-region) within the texture.
       *
       * @param rect Integer pixel rectangle in texture space.
       */
      FLINT_API void setTextureRect(const IntRect &rect);
      /**
       * @brief Set the world-space position of the sprite's local origin.
       *
       * @param pos World-space position of the sprite origin.
       */
      FLINT_API void setPosition(const Vec2f &pos);
      /**
       * @brief Set per-axis scale factors.
       *
       * @param scale Scale (1, 1) = original texture size.
       */
      FLINT_API void setScale(const Vec2f &scale);
      /**
       * @brief Set the local pivot point used for rotation and positioning.
       *
       * @param origin Pivot in local (object) space.
       */
      FLINT_API void setOrigin(const Vec2f &origin);
      /**
       * @brief Set the rotation angle.
       *
       * @param rotation Angle in radians.
       */
      FLINT_API void setRotation(float rotation);
      /**
       * @brief Set the RGBA tint color multiplied against the texture.
       *
       * @param color Tint color (white = no tint).
       */
      FLINT_API void setColor(const Color &color);
      /**
       * @brief Translate the sprite by @p offset.
       *
       * @param offset World-space delta to add to the current position.
       */
      FLINT_API void move(const Vec2f &offset);

      /** @brief Get the current source rectangle in texture space.*/
      FLINT_API const FloatRect &getSrcRect() const;

      /** @brief Get the current destination rectangle in world space.*/
      FLINT_API const FloatRect &getDstRect() const;
      /** @brief Get the current world-space position. */
      FLINT_API const Vec2f &getPosition() const;
      /** @brief Get the current scale factors. */
      FLINT_API const Vec2f &getScale() const;
      /** @brief Get the current rotation angle in radians.*/
      FLINT_API float getRotation() const;
      /** @brief Get the current local pivot point.*/
      FLINT_API const Vec2f &getOrigin() const;
      /** @brief Get the current tint color.*/
      FLINT_API const Color &getColor() const;

    private:
      FloatRect m_srcRect = {
          {0, 0},
          {0, 0}
      };
      FloatRect m_dstRect = {
          {0, 0},
          {0, 0}
      };
      Vec2f m_position = {0, 0};
      Vec2f m_scale = {1, 1};
      float m_rotation = 0.0f;
      Vec2f m_origin = {0, 0};
      Color m_color = {255, 255, 255, 255};
  };

}
