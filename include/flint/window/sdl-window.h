// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once
#include "IWindow.h"

#include "flint/core/config.h"
#include "flint/core/log.h"
#include "flint/graphics/gpu/gpu-context.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_render.h>

namespace Flint {
  /**
   * @brief SDL3 window implementation that also exposes the SDL GPU context.
   *
   * Implements both IWindow (for event polling and presentation) and
   * IGPUContext (for GPU device, command buffer, and render pass access).
   * The Application and GPURenderer obtain GPU handles through this class
   * without depending on any other platform type.
   */
  class SdlWindow : public IWindow, public Flint::IGPUContext {
    public:
      /**
       * @brief Create and show an SDL window.
       *
       * @param config Application configuration
       */
      explicit SdlWindow(const ApplicationConfig &config, GRAPHICS_BACKEND backend);
      ~SdlWindow() override;

      void display() override;
      bool isOpen() const override;
      void setMouseCursor(CursorType type) override;
      void pollEvents(const std::function<void(const AppEvent &)> &handler) override;

      /** @brief Set the window title. */
      void setTitle(const std::string &name) override {
        SDL_SetWindowTitle(m_window, name.c_str());
      }

      /** @brief Signal that the window should close at the end of the current frame. */
      void close() override {
        m_running = false;
      }

      /** @brief Return the current window size in pixels. */
      Flint::Vec2i getSize() const override {
        int width, height;
        SDL_GetWindowSizeInPixels(m_window, &width, &height);
        return {width, height};
      }

      /** @brief Return the current mouse cursor position in window-space pixels. */
      Flint::Vec2f getMousePosition() const override {
        float x, y;
        SDL_GetMouseState(&x, &y);
        return {x * SDL_GetWindowPixelDensity(m_window), y * SDL_GetWindowPixelDensity(m_window)};
      }

      /** @brief Pass-through pixel-to-coord mapping (no scaling applied). */
      Flint::Vec2f mapPixelToCoords(Flint::Vec2f pixel) const override {
        return {static_cast<float>(pixel.x * SDL_GetWindowPixelDensity(m_window)),
                static_cast<float>(pixel.y * SDL_GetWindowPixelDensity(m_window))};
      }

      void addGlobalEventListener(std::function<void(const AppEvent &)> callback) override;
      bool hasFocus() const override;

      void *getNativeHandle() const override {
        return static_cast<void *>(m_window);
      }

      /** @brief Store the SDL GPU device created by the renderer (IGPUContext). */
      void setGPUDevice(SDL_GPUDevice *device) override {
        m_gpuDevice = device;
      }

      /** @brief Return the SDL GPU device (IGPUContext). */
      SDL_GPUDevice *getGPUDevice() override {
        return m_gpuDevice;
      }

      /** @brief Return the current frame's command buffer (IGPUContext). */
      SDL_GPUCommandBuffer *getCommandBuffer() override {
        return m_commandBuffer;
      }

      /** @brief Return the current frame's render pass (IGPUContext). */
      SDL_GPURenderPass *getRenderPass() override {
        return m_renderPass;
      }

      /** @brief Return true if the window is in fullscreen mode. */
      bool isFullscreen() const override {
        SDL_WindowFlags flags = SDL_GetWindowFlags(m_window);
        return (flags & SDL_WINDOW_FULLSCREEN) != 0;
      }

      /**
       * @brief Enter or exit fullscreen mode.
       *
       * @param fullscreen true to enter SDL_WINDOW_FULLSCREEN mode.
       */
      void setFullscreen(bool fullscreen) override {
        SDL_SetWindowFullscreen(m_window, fullscreen ? SDL_WINDOW_FULLSCREEN : 0);
      }

    private:
      SDL_Window           *m_window = nullptr;
      SDL_Renderer         *m_renderer = nullptr;
      SDL_GPUDevice        *m_gpuDevice = nullptr;
      SDL_GPUCommandBuffer *m_commandBuffer = nullptr;
      SDL_GPURenderPass    *m_renderPass = nullptr;
      bool                  m_running = true;

      std::vector<std::function<void(const AppEvent &)>> m_globalEventListeners;
  };
}
