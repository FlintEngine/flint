// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once
#include "flint/core/api.h"

#include <SDL3/SDL_render.h>

namespace Flint {
  /**
   * @brief Owns an SDL_Texture loaded from memory or created as a render target.
   *
   */
  class Texture {
    public:
      Texture() = default;

      virtual ~Texture() {
        free();
      }

      Texture(const Texture &) = delete;

      Texture &operator=(const Texture &) = delete;

      /** @brief Move constructor; transfers SDL_Texture ownership from the @p other. */
      FLINT_API Texture(Texture &&other) noexcept;

      /** @brief Move-assignment; releases current texture then steals from the @p other. */
      FLINT_API Texture &operator=(Texture &&other) noexcept;

      /**
       * @brief Load a texture from an in-memory image file.
       *
       * Decodes the image with SDL_image, creates an SDL_Texture from the
       * resulting surface, and applies nearest-neighbor scaling.
       *
       * @param renderer SDL renderer to create the texture on.
       * @param data     Pointer to raw image file bytes.
       * @param size     Number of bytes in @p data.
       * @return true on success.
       */
      FLINT_API bool loadFromMemory(SDL_Renderer *renderer, const void *data, size_t size);

      FLINT_API void free();

      /** @brief Return the underlying SDL_Texture handle. */
      FLINT_API SDL_Texture *getSDLTexture() const;

      /** @brief Return the texture width in pixels. */
      FLINT_API int getWidth() const;

      /** @brief Return the texture height in pixels. */
      FLINT_API int getHeight() const;

      /**
       * @brief Create a render-target texture of the given dimensions.
       *
       * Any existing texture is freed before the new one is created.
       *
       * @param renderer SDL renderer.
       * @param width    Target width in pixels.
       * @param height   Target height in pixels.
       * @return true on success.
       */
      FLINT_API bool createRenderTarget(SDL_Renderer *renderer, int width, int height);

      FLINT_API static Texture fromRenderer(SDL_Renderer *renderer, int width, int height);

    private:
      SDL_Renderer *m_renderer = nullptr;
      SDL_Texture  *m_texture = nullptr;
      int           m_width = 0, m_height = 0;
  };
}
