#pragma once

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
      Texture(Texture &&other) noexcept {
        m_texture = other.m_texture;
        m_width = other.m_width;
        m_height = other.m_height;
        m_renderer = other.m_renderer;

        other.m_texture = nullptr;
        other.m_width = 0;
        other.m_height = 0;
        other.m_renderer = nullptr;
      }

      /** @brief Move-assignment; releases current texture then steals from the @p other. */
      Texture &operator=(Texture &&other) noexcept {
        if (this != &other) {
          free();
          m_texture = other.m_texture;
          m_width = other.m_width;
          m_height = other.m_height;
          m_renderer = other.m_renderer;

          other.m_texture = nullptr;
          other.m_width = 0;
          other.m_height = 0;
          other.m_renderer = nullptr;
        }
        return *this;
      }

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
      bool loadFromMemory(SDL_Renderer *renderer, const void *data, size_t size) {
        this->m_renderer = renderer;
        SDL_IOStream *rw = SDL_IOFromConstMem(data, static_cast<int>(size));
        if (!rw) {
          return false;
        }

        SDL_Surface *surface = IMG_Load_IO(rw, false);
        if (!surface) {
          return false;
        }

        m_texture = SDL_CreateTextureFromSurface(renderer, surface);
        if (!m_texture) {
          SDL_DestroySurface(surface);
          return false;
        }

        m_width = surface->w;
        m_height = surface->h;
        SDL_SetTextureScaleMode(m_texture, SDL_SCALEMODE_NEAREST);
        SDL_DestroySurface(surface);
        return true;
      }

      void free() {
        if (m_texture) {
          SDL_DestroyTexture(m_texture);
          m_texture = nullptr;
        }
        m_width = m_height = 0;
        m_renderer = nullptr;
      }

      /** @brief Return the underlying SDL_Texture handle. */
      SDL_Texture *getSDLTexture() const {
        return m_texture;
      }

      /** @brief Return the texture width in pixels. */
      int getWidth() const {
        return m_width;
      }

      /** @brief Return the texture height in pixels. */
      int getHeight() const {
        return m_height;
      }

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
      bool createRenderTarget(SDL_Renderer *renderer, int width, int height) {
        free();
        this->m_renderer = renderer;

        m_texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET,
                                      width, height);
        if (!m_texture) {
          return false;
        }

        this->m_width = width;
        this->m_height = height;
        SDL_SetTextureScaleMode(m_texture, SDL_SCALEMODE_NEAREST);
        return true;
      }

      static Texture fromRenderer(SDL_Renderer *renderer, int width, int height) {
        Texture result = {};

        SDL_Surface *surface = SDL_RenderReadPixels(renderer, nullptr);
        if (!surface) {
          return result;
        }

        SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
        if (!texture) {
          SDL_DestroySurface(surface);
          return result;
        }

        result.m_texture = texture;
        result.m_width = surface->w;
        result.m_height = surface->h;
        result.m_renderer = renderer;
        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);

        SDL_DestroySurface(surface);
        return result;
      }

    private:
      SDL_Renderer *m_renderer = nullptr;
      SDL_Texture  *m_texture = nullptr;
      int           m_width = 0, m_height = 0;
  };
}