#pragma once
#include "../shaders.h"

#include <spdlog/spdlog.h>

#include <SDL3/SDL_gpu.h>

namespace Flint {
  /**
   * @brief GPU pipeline for rendering textured sprites.
   *
   * Alpha-blended triangle-list pipeline.  Expects a vertex buffer with:
   * - location 0: float3 (xyz position)
   * - location 1: float2 (uv texcoord)
   */
  class SpritePipeline {
    public:
      SpritePipeline() = default;

      virtual ~SpritePipeline() {
        cleanup();
      }

      SpritePipeline(const SpritePipeline &) = delete;
      SpritePipeline &operator=(const SpritePipeline &) = delete;

      /**
       * @brief Create the SDL GPU graphics pipeline with embedded shaders.
       *
       * @param device           SDL GPU device.
       * @param shaderFormat     Backend shader format (SPIRV, MSL, DXIL).
       * @param swapchainFormat  Color-target format matching the swap chain.
       * @return true on success.
       */
      bool initialize(SDL_GPUDevice *device, ShaderFormat shaderFormat,
                      SDL_GPUTextureFormat swapchainFormat);

      /**
       * @brief Bind this pipeline to the active render pass.
       *
       * @param renderPass Active SDL GPU render pass.
       */
      void bind(SDL_GPURenderPass *renderPass) const {
        if (!pipeline_) {
          spdlog::warn("SpritePipeline: Attempted to bind null pipeline");
          return;
        }
        if (!renderPass) {
          spdlog::error("SpritePipeline: Cannot bind pipeline to null render pass");
          return;
        }
        SDL_BindGPUGraphicsPipeline(renderPass, pipeline_);
      }

      /**
       * @brief Return true if initialize() has been called successfully.
       */
      bool isInitialized() const {
        return pipeline_ != nullptr;
      }

      /**
       * @brief Return the raw SDL GPU graphics pipeline handle.
       */
      SDL_GPUGraphicsPipeline *getPipeline() const {
        return pipeline_;
      }

      /**
       * @brief Release the SDL GPU pipeline object.
       */
      void cleanup() {
        m_shader.reset();
        if (device_ && pipeline_) {
          SDL_ReleaseGPUGraphicsPipeline(device_, pipeline_);
          pipeline_ = nullptr;
        }
      }

    private:
      SDL_GPUDevice           *device_ = nullptr;
      SDL_GPUGraphicsPipeline *pipeline_ = nullptr;

      std::unique_ptr<Shader> m_shader;
  };

}