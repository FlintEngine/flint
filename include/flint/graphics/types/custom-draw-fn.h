// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once
#include "flint/math/types.h"

#include <SDL3/SDL_gpu.h>

#include <functional>

namespace Flint {
  class GPURenderer;

  /**
   * @brief Callback for raw-GPU draw operations injected into the submission stream via
   * RenderQueue::custom().
   *
   * @param renderer Reference to the active GPU renderer instance.
   * @param renderPass Pointer to the live SDL GPU render pass handle.
   * @param commandBuffer Pointer to the active SDL GPU command buffer handle.
   * @param cameraView Active camera view bounds in world space for custom coordinate
   * transformations.
   *
   * @note Custom callbacks execute in the exact submission sequence relative to surrounding
   * quad/primitive draws.
   * @warning Do NOT store or retain pointers to \p renderPass or \p commandBuffer beyond the
   * execution scope of the callback.
   */
  using CustomDrawFn =
      std::function<void(GPURenderer &renderer, SDL_GPURenderPass *renderPass,
                         SDL_GPUCommandBuffer *commandBuffer, const FloatRect &cameraView)>;

  /**
   * @brief Callback for deferred GPU resource upload operations deferred via
   * RenderQueue::deferUpload().
   *
   * @param commandBuffer Pointer to the active pre-render command buffer handle.
   *
   * @note Deferred upload callbacks execute during the pre-render transfer phase before any draw
   * passes occur.
   */
  using UploadCallbackFn = std::function<void(SDL_GPUCommandBuffer *commandBuffer)>;
}