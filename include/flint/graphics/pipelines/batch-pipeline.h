// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/graphics/pipelines/pipeline-base.h"

#include <SDL3/SDL_gpu.h>

#include <memory>

namespace Flint {

  /**
   * @class BatchPipeline
   * @brief Graphics pipeline for primary 2D batched quad geometry and procedural shapes.
   *
   * Manages shader loading, vertex buffer layout configuration (matching BatchVertex),
   * and pipeline creation for textured quads, colored rects, and procedural SDF circles/rings.
   *
   * @see BatchVertex
   * @see RenderQueue
   */
  class BatchPipeline : public Pipeline {
    public:
      BatchPipeline() = default;
      ~BatchPipeline() override = default;

      BatchPipeline(const BatchPipeline &) = delete;
      BatchPipeline &operator=(const BatchPipeline &) = delete;

      /**
       * @brief Initialize the batch pipeline with shader assets and swapchain target formats.
       *
       * Loads the batch vertex/fragment shaders and builds the underlying GPU pipeline
       * with standard alpha blending enabled.
       *
       * @param device Pointer to the active SDL GPU device.
       * @param shaderFormat Active GPU shader format (e.g., SPIR-V, MSL, DXBC).
       * @param swapchainFormat Target render pass color format.
       * @return true if initialization succeeded, false otherwise.
       */
      bool initialize(SDL_GPUDevice *device, ShaderFormat shaderFormat,
                      SDL_GPUTextureFormat swapchainFormat);

      /**
       * @brief Check whether the underlying GPU pipeline handle is created and ready.
       * @return true if initialized and valid.
       */
      [[nodiscard]] bool isInitialized() const {
        return getPipeline() != nullptr;
      }

      /**
       * @brief Release batch shader resources and reset base pipeline state.
       */
      void cleanup() {
        m_batchShader.reset();
        Pipeline::cleanup();
      }

    protected:
      /**
       * @brief Configure pipeline vertex layout, shader stages, and blend states.
       *
       * **Attribute Layout (28-byte stride, matching BatchVertex):**
       * - Attribute 0 (`location = 0`): Position (`FLOAT2`, offset 0)
       * - Attribute 1 (`location = 1`): UV (`FLOAT2`, offset 8)
       * - Attribute 2 (`location = 2`): Color (`UBYTE4_NORM`, offset 16)
       * - Attribute 3 (`location = 3`): ShapeParams (`FLOAT2`, offset 20)
       *
       * **Blend State:**
       * Configures standard non-premultiplied alpha blending for color target attachments:
       * - Source Color Factor: `SRC_ALPHA`
       * - Destination Color Factor: `ONE_MINUS_SRC_ALPHA`
       * - Color Operation: `ADD`
       * - Source Alpha Factor: `ONE`
       * - Destination Alpha Factor: `ONE_MINUS_SRC_ALPHA`
       * - Alpha Operation: `ADD`
       *
       * @param pipelineInfo Pipeline creation descriptor structure to populate.
       * @return true if configuration succeeded.
       */
      bool configurePipeline(SDL_GPUGraphicsPipelineCreateInfo &pipelineInfo) override;

    private:
      SDL_GPUVertexAttribute m_attributes[4] =
          {};  ///< Vertex attribute descriptors matching BatchVertex.
      std::unique_ptr<Shader> m_batchShader;  ///< Batch shader wrapper handle.
  };

}
