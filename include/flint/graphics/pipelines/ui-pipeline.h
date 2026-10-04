// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once
#include "flint/graphics/pipelines/pipeline-base.h"

#include <SDL3/SDL_gpu.h>

namespace Flint {
  /**
   * @brief Vertex uniforms for the UI pipeline.
   *
   * - @c screenSize: render-target dimensions in pixels, used for pixel-to-NDC conversion.
   * - @c offset: optional screen-space translation applied before conversion.
   */
  struct UIVertexUniforms {
      float screenSize[2]; /**< Render-target width and height in pixels. */
      float offset[2];     /**< Screen-space translation offset (default 0, 0). */
  };

  /**
   * @brief Fragment uniforms for the UI pipeline.
   *
   * - @c color: RGBA tint multiplied against the sampled texture.
   */
  struct UIFragmentUniforms {
      float color[4]; /**< RGBA tint color, each channel in [0, 1]. */
  };

  /**
   * @brief Alpha-blended pipeline for rendering UI elements (text, panels, icons).
   *
   * Vertex buffer layout:
   * - location 0: float2 (xy position, in pixels)
   * - location 1: float2 (uv texcoord)
   */
  class UIPipeline : public Pipeline {
    public:
      UIPipeline() = default;

      virtual ~UIPipeline() override = default;

      UIPipeline(const UIPipeline &) = delete;
      UIPipeline &operator=(const UIPipeline &) = delete;

      /**
       * @brief Create the GPU graphics pipeline with alpha blending enabled.
       *
       * @param device           SDL GPU device.
       * @param shaderFormat     Backend shader format (SPIRV, MSL, DXIL).
       * @param swapchainFormat  Color-target format matching the swap chain.
       * @return true on success.
       */
      bool initialize(SDL_GPUDevice *device, ShaderFormat shaderFormat,
                      SDL_GPUTextureFormat swapchainFormat);

      /**
       * @brief Upload vertex uniforms (screen size and offset) to the vertex stage.
       *
       * @param commandBuffer Active command buffer.
       * @param uniforms      Data to upload.
       */
      static void setVertexUniforms(SDL_GPUCommandBuffer   *commandBuffer,
                                    const UIVertexUniforms &uniforms);

      /**
       * @brief Upload fragment uniforms (tint color) to the fragment stage.
       *
       * @param commandBuffer Active command buffer.
       * @param uniforms      Data to upload.
       */
      static void setFragmentUniforms(SDL_GPUCommandBuffer     *commandBuffer,
                                      const UIFragmentUniforms &uniforms);

      /**
       * @brief Build a UIVertexUniforms value.
       *
       * @param screenWidth  Render-target width in pixels.
       * @param screenHeight Render-target height in pixels.
       * @param offsetX      Horizontal translation offset (default 0).
       * @param offsetY      Vertical translation offset (default 0).
       */
      static UIVertexUniforms buildVertexUniforms(float screenWidth, float screenHeight,
                                                  float offsetX = 0.0f, float offsetY = 0.0f);

      /**
       * @brief Build a UIFragmentUniforms value.
       *
       * @param r Red   channel in [0, 1].
       * @param g Green channel in [0, 1].
       * @param b Blue  channel in [0, 1].
       * @param a Alpha channel in [0, 1].
       */
      static UIFragmentUniforms buildFragmentUniforms(float r, float g, float b, float a);

      /**
       * @brief Release the pipeline and its shader.
       */
      void cleanup();

    private:
      using inherited = Pipeline;
      std::unique_ptr<Shader> m_shader;
  };
}
