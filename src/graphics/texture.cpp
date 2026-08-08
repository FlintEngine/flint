// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/graphics/texture.h"

#include <SDL3_image/SDL_image.h>

namespace Flint {
  Texture::Texture(Texture &&other) noexcept {
    m_texture = other.m_texture;
    m_width = other.m_width;
    m_height = other.m_height;
    m_renderer = other.m_renderer;

    other.m_texture = nullptr;
    other.m_width = 0;
    other.m_height = 0;
    other.m_renderer = nullptr;
  }

  Texture &Texture::operator=(Texture &&other) noexcept {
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

  bool Texture::loadFromMemory(SDL_Renderer *renderer, const void *data, size_t size) {
    this->m_renderer = renderer;
    SDL_IOStream *rw = SDL_IOFromConstMem(data, static_cast<int>(size));
    if (!rw) {
      return false;
    }

    SDL_Surface *surface = IMG_Load_IO(rw, true);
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

  void Texture::free() {
    if (m_texture) {
      SDL_DestroyTexture(m_texture);
      m_texture = nullptr;
    }
    m_width = m_height = 0;
    m_renderer = nullptr;
  }

  SDL_Texture *Texture::getSDLTexture() const {
    return m_texture;
  }

  int Texture::getWidth() const {
    return m_width;
  }

  int Texture::getHeight() const {
    return m_height;
  }

  bool Texture::createRenderTarget(SDL_Renderer *renderer, int width, int height) {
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

  Texture Texture::fromRenderer(SDL_Renderer *renderer, int width, int height) {
    Texture result = {};
    if (width <= 0 || height <= 0) {
      return result;
    }
    SDL_Rect readRect;
    readRect.x = 0;
    readRect.y = 0;
    readRect.w = width;
    readRect.h = height;

    SDL_Surface *surface = SDL_RenderReadPixels(renderer, &readRect);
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

}