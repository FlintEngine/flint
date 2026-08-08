// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once
#include <SDL3/SDL_gpu.h>

namespace Flint {
  /**
   * @brief Interface that exposes low-level SDL GPU objects from a window implementation.
   *
   * SdlWindow implements both IWindow and IGPUContext, allowing the renderer to
   * obtain the GPU device, command buffer, and render pass without depending on
   * a concrete window type.
   */
  class IGPUContext {
    public:
      virtual ~IGPUContext() = default;

      /**
       * @brief Store the SDL GPU device created by the renderer.
       *
       * @param device Owning SDL_GPUDevice pointer.
       */
      virtual void setGPUDevice(SDL_GPUDevice *device) = 0;

      /**
       * @brief Return the SDL GPU device associated with this context.
       *
       * @return Non-owning pointer to the device, or nullptr if not yet set.
       */
      virtual SDL_GPUDevice *getGPUDevice() = 0;

      /**
       * @brief Return the current frame's command buffer.
       *
       * Valid only between GPURenderer::beginFrame() and endFrame().
       *
       * @return Non-owning pointer to the command buffer.
       */
      virtual SDL_GPUCommandBuffer *getCommandBuffer() = 0;

      /**
       * @brief Return the current frame's render pass.
       *
       * Valid only while a render pass is active.
       *
       * @return Non-owning pointer to the render pass.
       */
      virtual SDL_GPURenderPass *getRenderPass() = 0;
  };
}