// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/core/log.h"
#include "flint/graphics/gpu/gpu-context.h"
#include "flint/window/IWindow.h"

namespace Flint {

  /**
   * @brief Helper that extracts SDL GPU objects from an IWindow via dynamic_cast.
   *
   * IWindow implementations that also implement IGPUContext (e.g. SdlWindow)
   * can be queried through these static helpers without including the concrete
   * window type.
   */
  class GPUWindowCast {
    public:
      /**
       * @brief Cast @p window to IGPUContext.
       *
       * Logs an error and returns nullptr if @p window is null or does not
       * implement IGPUContext.
       *
       * @param window The window to cast.
       * @return Pointer to the IGPUContext interface, or nullptr on failure.
       */
      static IGPUContext *getGPUContext(Flint::IWindow *window) {
        if (!window) {
          FLINT_ENGINE_ERROR("Cannot get GPU context from null window");
          return nullptr;
        }

        auto gpuContext = dynamic_cast<IGPUContext *>(window);

        if (!gpuContext) {
          FLINT_ENGINE_ERROR("Window does not support GPU context interface");
        }

        return gpuContext;
      }

      /**
       * @brief Return the SDL_GPUDevice from @p window.
       *
       * @param window Source window.
       * @return The GPU device, or nullptr if unavailable.
       */
      static SDL_GPUDevice *getDevice(Flint::IWindow *window) {
        IGPUContext *ctx = getGPUContext(window);
        return ctx ? ctx->getGPUDevice() : nullptr;
      }

      /**
       * @brief Store @p device inside the GPU context of @p window.
       *
       * @param window Target window.
       * @param device SDL_GPUDevice to store.
       */
      static void setGPUDevice(Flint::IWindow *window, SDL_GPUDevice *device) {
        IGPUContext *ctx = getGPUContext(window);
        if (ctx) {
          ctx->setGPUDevice(device);
        }
      }

      /**
       * @brief Return the current frame's command buffer from @p window.
       *
       * @param window Source window.
       * @return The command buffer, or nullptr if unavailable.
       */
      static SDL_GPUCommandBuffer *getCommandBuffer(Flint::IWindow *window) {
        IGPUContext *ctx = getGPUContext(window);
        return ctx ? ctx->getCommandBuffer() : nullptr;
      }

      /**
       * @brief Return the current frame's render pass from @p window.
       *
       * @param window Source window.
       * @return The render pass, or nullptr if unavailable.
       */
      static SDL_GPURenderPass *getRenderPass(Flint::IWindow *window) {
        IGPUContext *ctx = getGPUContext(window);
        return ctx ? ctx->getRenderPass() : nullptr;
      }
  };
}
