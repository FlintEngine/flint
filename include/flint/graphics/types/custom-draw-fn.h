#pragma once
#include "flint/math/types.h"

#include <SDL3/SDL_gpu.h>

#include <functional>

namespace Flint {
  class GPURenderer;

  using CustomDrawFn =
      std::function<void(GPURenderer &renderer, SDL_GPURenderPass *renderPass,
                         SDL_GPUCommandBuffer *commandBuffer, const FloatRect &cameraView)>;
  using UploadCallbackFn = std::function<void(SDL_GPUCommandBuffer *)>;
}