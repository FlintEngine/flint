#pragma once
#include "pipeline-base.h"

#include <SDL3/SDL_gpu.h>

namespace Flint {
  /**
   * @brief Vertex-stage uniform data for the UI pipeline.
   *
   * Carries the logical screen size (used for pixel-to-NDC conversion)
   * and an optional screen-space translation offset.
   */
  struct LegacyUIVertexUniforms {
      float screenSize[2]; /**< Logical render target dimensions (width, height) in pixels. */
      float offset[2];     /**< Screen-space translation offset applied before conversion. */
  };

  /**
   * @brief Fragment-stage uniform data for the UI pipeline.
   *
   * Provides a single tint color that is multiplied against the sampled texture.
   */
  struct LegacyUIFragmentUniforms {
      float color[4]; /**< RGBA tint color in [0, 1] per channel. */
  };

  /**
   * @brief GPU pipeline for rendering UI elements (text, panels, icons).
   *
   * Extends Pipeline with standard alpha blending.  Provides convenience
   * helpers for uploading per-draw vertex and fragment uniforms and for
   * constructing the uniform structs from scalar arguments.
   */
  class LegacyUIPipeline : public Pipeline {
    public:
      LegacyUIPipeline(SDL_GPUDevice *device)
        : Pipeline(device) {
      }

      /**
       * @brief Create the underlying graphics pipeline with alpha blending.
       *
       * @param shader Shader whose vertex stage expects LegacyUIVertexUniforms and
       *               whose fragment stage expects a sampler and LegacyUIFragmentUniforms.
       * @return true on success.
       */
      bool initialize(Shader *shader) {
        PipelineConfig config;
        config.enableBlending = true;
        config.srcColorBlend = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        config.dstColorBlend = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        config.srcAlphaBlend = SDL_GPU_BLENDFACTOR_ONE;
        config.dstAlphaBlend = SDL_GPU_BLENDFACTOR_ZERO;

        return Pipeline::initialize(shader, config);
      }

      /**
       * @brief Push screen-size and offset uniforms to the vertex stage.
       *
       * @param commandBuffer      Active command buffer.
       * @param uniforms Vertex uniform data to upload.
       */
      void setVertexUniforms(SDL_GPUCommandBuffer         *commandBuffer,
                             const LegacyUIVertexUniforms &uniforms) {
        SDL_PushGPUVertexUniformData(commandBuffer, 0, &uniforms, sizeof(LegacyUIVertexUniforms));
      }

      /**
       * @brief Push tint color uniforms to the fragment stage.
       *
       * @param commandBuffer      Active command buffer.
       * @param uniforms Fragment uniform data to upload.
       */
      void setFragmentUniforms(SDL_GPUCommandBuffer           *commandBuffer,
                               const LegacyUIFragmentUniforms &uniforms) {
        SDL_PushGPUFragmentUniformData(commandBuffer, 0, &uniforms,
                                       sizeof(LegacyUIFragmentUniforms));
      }

      /**
       * @brief Convenience factory for LegacyUIVertexUniforms.
       *
       * @param screenWidth  Logical render-target width in pixels.
       * @param screenHeight Logical render-target height in pixels.
       * @param offsetX      Optional horizontal translation offset.
       * @param offsetY      Optional vertical translation offset.
       * @return A populated LegacyUIVertexUniforms struct.
       */
      static LegacyUIVertexUniforms buildVertexUniforms(float screenWidth, float screenHeight,
                                                        float offsetX = 0.0f,
                                                        float offsetY = 0.0f) {
        LegacyUIVertexUniforms uniforms;
        uniforms.screenSize[0] = screenWidth;
        uniforms.screenSize[1] = screenHeight;
        uniforms.offset[0] = offsetX;
        uniforms.offset[1] = offsetY;
        return uniforms;
      }

      /**
       * @brief Convenience factory for LegacyUIFragmentUniforms.
       *
       * @param r Red   channel in [0, 1].
       * @param g Green channel in [0, 1].
       * @param b Blue  channel in [0, 1].
       * @param a Alpha channel in [0, 1].
       * @return A populated LegacyUIFragmentUniforms struct.
       */
      static LegacyUIFragmentUniforms buildFragmentUniforms(float r, float g, float b, float a) {
        LegacyUIFragmentUniforms uniforms;
        uniforms.color[0] = r;
        uniforms.color[1] = g;
        uniforms.color[2] = b;
        uniforms.color[3] = a;
        return uniforms;
      }
  };
}