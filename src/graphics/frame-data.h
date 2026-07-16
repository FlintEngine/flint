#pragma once
#include "flint/graphics/types/batch-vertex.h"
#include "flint/graphics/types/custom-draw-fn.h"

#include <SDL3/SDL_gpu.h>

#include <cstdint>
#include <vector>

namespace Flint {
  struct FrameData {
      struct Run {
          enum class Kind {
            Geometry,
            Lines,
            Custom
          };
          Kind                 kind;
          SDL_GPUTexture      *texture;
          SDL_GPUSampler      *sampler;
          SDL_GPUPrimitiveType primitiveType;

          uint32_t firstIndex, indexCount;
          uint32_t firstVertex, vertexCount;

          CustomDrawFn customFn;
      };

      SDL_GPUTexture               *whiteTexture;
      SDL_GPUSampler               *whiteSampler;
      std::vector<BatchVertex>      geoVerts;
      std::vector<uint32_t>         geoIndices;
      std::vector<GPULineVertex>    lineVerts;
      std::vector<Run>              runs;
      std::vector<UploadCallbackFn> uploadCallbacks;

      SDL_GPUBuffer         *geoVBO = nullptr, *geoIBO = nullptr, *lineVBO = nullptr;
      Uint32                 geoVBOCapacity = 0, geoIBOCapacity = 0, lineVBOCapacity = 0;
      SDL_GPUTransferBuffer *staging = nullptr;
      Uint32                 stagingCapacity = 0;
  };
}