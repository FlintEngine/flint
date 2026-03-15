#pragma once
#include "../shaders.h"

#include <spdlog/spdlog.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_gpu.h>

namespace Flint {
  /**
   * Pipeline for rendering primitives (lines, line strips, points)
   * Manages multiple pipeline variants for different primitive types
   */
  class PrimitivePipeline {
    public:
      PrimitivePipeline() = default;

      ~PrimitivePipeline() {
        cleanup();
      }

      /**
       * Initialize the primitive pipeline with a shader
       * @param device GPU device
       * @param shader Shader containing vertex and fragment shaders
       * @param swapchainFormat Format of the swapchain/render target
       * @return true if initialization succeeded
       */
      bool initialize(SDL_GPUDevice *device, Shader *shader, SDL_GPUTextureFormat swapchainFormat) {
        if (!device) {
          spdlog::error("PrimitivePipeline: Null device provided");
          return false;
        }

        if (!shader || !shader->getVertexShader() || !shader->getFragmentShader()) {
          spdlog::error("PrimitivePipeline: Invalid shader provided");
          return false;
        }

        this->device = device;
        cleanup();

        SDL_GPUVertexAttribute attrs[2]{};
        attrs[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
        attrs[0].location = 0;
        attrs[0].offset = 0;

        attrs[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;
        attrs[1].location = 1;
        attrs[1].offset = sizeof(float) * 2;

        SDL_GPUVertexBufferDescription vbDesc{};
        vbDesc.slot = 0;
        vbDesc.pitch = sizeof(float) * 6;  // 2 floats (pos) + 4 floats (color)
        vbDesc.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;

        SDL_GPUVertexInputState vertexInput{};
        vertexInput.vertex_attributes = attrs;
        vertexInput.num_vertex_attributes = 2;
        vertexInput.vertex_buffer_descriptions = &vbDesc;
        vertexInput.num_vertex_buffers = 1;

        SDL_GPUColorTargetDescription colorTarget{};
        colorTarget.format = swapchainFormat;
        colorTarget.blend_state.enable_blend = true;
        colorTarget.blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        colorTarget.blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        colorTarget.blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
        colorTarget.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        colorTarget.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        colorTarget.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;

        SDL_GPUGraphicsPipelineTargetInfo targetInfo{};
        targetInfo.color_target_descriptions = &colorTarget;
        targetInfo.num_color_targets = 1;

        SDL_GPUGraphicsPipelineCreateInfo pipelineInfo{};
        pipelineInfo.vertex_shader = shader->getVertexShader();
        pipelineInfo.fragment_shader = shader->getFragmentShader();
        pipelineInfo.vertex_input_state = vertexInput;
        pipelineInfo.target_info = targetInfo;

        pipelineInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_LINELIST;
        linePipeline = SDL_CreateGPUGraphicsPipeline(device, &pipelineInfo);
        if (!linePipeline) {
          spdlog::error("PrimitivePipeline: Failed to create line pipeline: {}", SDL_GetError());
          return false;
        }

        pipelineInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_LINESTRIP;
        lineStripPipeline = SDL_CreateGPUGraphicsPipeline(device, &pipelineInfo);
        if (!lineStripPipeline) {
          spdlog::error("PrimitivePipeline: Failed to create line strip pipeline: {}",
                        SDL_GetError());
          cleanup();
          return false;
        }

        pipelineInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_POINTLIST;
        pointPipeline = SDL_CreateGPUGraphicsPipeline(device, &pipelineInfo);
        if (!pointPipeline) {
          spdlog::error("PrimitivePipeline: Failed to create point pipeline: {}", SDL_GetError());
          cleanup();
          return false;
        }

        spdlog::info("PrimitivePipeline: Initialized (lines, line strips, points)");
        return true;
      }

      /**
       * Bind the appropriate pipeline for the given primitive type
       * @param renderPass Active render pass
       * @param primitiveType Type of primitive to render
       */
      void bind(SDL_GPURenderPass *renderPass, SDL_GPUPrimitiveType primitiveType) const {
        if (!renderPass) {
          spdlog::error("PrimitivePipeline: Cannot bind to null render pass");
          return;
        }

        SDL_GPUGraphicsPipeline *pipeline = nullptr;
        switch (primitiveType) {
          case SDL_GPU_PRIMITIVETYPE_LINELIST:
            pipeline = linePipeline;
            break;
          case SDL_GPU_PRIMITIVETYPE_LINESTRIP:
            pipeline = lineStripPipeline;
            break;
          case SDL_GPU_PRIMITIVETYPE_POINTLIST:
            pipeline = pointPipeline;
            break;
          default:
            spdlog::warn("PrimitivePipeline: Unsupported primitive type");
            return;
        }

        if (pipeline) {
          SDL_BindGPUGraphicsPipeline(renderPass, pipeline);
        }
      }

      bool isInitialized() const {
        return linePipeline != nullptr && lineStripPipeline != nullptr && pointPipeline != nullptr;
      }

      void cleanup() {
        if (device) {
          if (linePipeline) {
            SDL_ReleaseGPUGraphicsPipeline(device, linePipeline);
            linePipeline = nullptr;
          }
          if (lineStripPipeline) {
            SDL_ReleaseGPUGraphicsPipeline(device, lineStripPipeline);
            lineStripPipeline = nullptr;
          }
          if (pointPipeline) {
            SDL_ReleaseGPUGraphicsPipeline(device, pointPipeline);
            pointPipeline = nullptr;
          }
        }
      }

    private:
      SDL_GPUDevice           *device = nullptr;
      SDL_GPUGraphicsPipeline *linePipeline = nullptr;
      SDL_GPUGraphicsPipeline *lineStripPipeline = nullptr;
      SDL_GPUGraphicsPipeline *pointPipeline = nullptr;
  };
}