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
       * @brief Create the SDL GPU graphics pipeline.
       *
       * @param device           SDL GPU device.
       * @param shader           Shader with one vertex uniform buffer, one fragment
       *                         sampler, and one fragment uniform buffer.
       * @param swapchainFormat  color-target format matching the swap chain.
       * @return true on success.
       */
      bool initialize(SDL_GPUDevice *device, Shader *shader, SDL_GPUTextureFormat swapchainFormat) {
        if (!device) {
          spdlog::error("SpritePipeline: Null device provided");
          return false;
        }

        if (!shader || !shader->getVertexShader() || !shader->getFragmentShader()) {
          spdlog::error("SpritePipeline: Invalid shader provided");
          return false;
        }

        device_ = device;
        cleanup();

        SDL_GPUVertexAttribute vertexAttributes[2] = {};
        vertexAttributes[0].location = 0;
        vertexAttributes[0].buffer_slot = 0;
        vertexAttributes[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
        vertexAttributes[0].offset = 0;

        vertexAttributes[1].location = 1;
        vertexAttributes[1].buffer_slot = 0;
        vertexAttributes[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
        vertexAttributes[1].offset = sizeof(float) * 3;

        SDL_GPUVertexBufferDescription vertexBufferDesc = {};
        vertexBufferDesc.slot = 0;
        vertexBufferDesc.pitch = sizeof(float) * 5;  // 3 (pos) + 2 (texcoord)
        vertexBufferDesc.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
        vertexBufferDesc.instance_step_rate = 0;

        SDL_GPUColorTargetDescription colorTarget = {};
        colorTarget.format = swapchainFormat;
        colorTarget.blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        colorTarget.blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        colorTarget.blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
        colorTarget.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        colorTarget.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        colorTarget.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
        colorTarget.blend_state.color_write_mask = 0xF;
        colorTarget.blend_state.enable_blend = true;
        colorTarget.blend_state.enable_color_write_mask = false;

        SDL_GPUGraphicsPipelineCreateInfo pipelineInfo = {};
        pipelineInfo.vertex_shader = shader->getVertexShader();
        pipelineInfo.fragment_shader = shader->getFragmentShader();

        pipelineInfo.vertex_input_state.vertex_buffer_descriptions = &vertexBufferDesc;
        pipelineInfo.vertex_input_state.num_vertex_buffers = 1;
        pipelineInfo.vertex_input_state.vertex_attributes = vertexAttributes;
        pipelineInfo.vertex_input_state.num_vertex_attributes = 2;

        pipelineInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;

        pipelineInfo.target_info.color_target_descriptions = &colorTarget;
        pipelineInfo.target_info.num_color_targets = 1;
        pipelineInfo.target_info.has_depth_stencil_target = false;

        pipelineInfo.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
        pipelineInfo.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
        pipelineInfo.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;

        pipelineInfo.multisample_state.sample_count = SDL_GPU_SAMPLECOUNT_1;
        pipelineInfo.multisample_state.sample_mask = 0;

        pipeline_ = SDL_CreateGPUGraphicsPipeline(device_, &pipelineInfo);
        if (!pipeline_) {
          spdlog::error("SpritePipeline: Failed to create graphics pipeline: {}", SDL_GetError());
          return false;
        }

        spdlog::info("SpritePipeline: Pipeline created successfully");
        return true;
      }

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
        if (device_ && pipeline_) {
          SDL_ReleaseGPUGraphicsPipeline(device_, pipeline_);
          pipeline_ = nullptr;
        }
      }

    private:
      SDL_GPUDevice           *device_ = nullptr;
      SDL_GPUGraphicsPipeline *pipeline_ = nullptr;
  };

  /**
   * @brief GPU pipeline for rendering solid-color shapes.
   *
   * Expected vertex format: float3 position + float2 uv (stride = 20 bytes).
   */
  class ShapePipeline {
    public:
      ShapePipeline() = default;

      virtual ~ShapePipeline() {
        cleanup();
      }

      ShapePipeline(const ShapePipeline &) = delete;
      ShapePipeline &operator=(const ShapePipeline &) = delete;

      /**
       * @brief Create the SDL GPU graphics pipeline.
       *
       * @param device           SDL GPU device.
       * @param shader           Shader with one vertex uniform buffer and one fragment sampler.
       * @param swapchainFormat  Color-target format matching the swap chain.
       * @return true on success.
       */
      bool initialize(SDL_GPUDevice *device, Shader *shader, SDL_GPUTextureFormat swapchainFormat) {
        if (!device) {
          spdlog::error("ShapePipeline: Null device provided");
          return false;
        }

        if (!shader || !shader->getVertexShader() || !shader->getFragmentShader()) {
          spdlog::error("ShapePipeline: Invalid shader provided");
          return false;
        }

        device_ = device;
        cleanup();

        SDL_GPUVertexAttribute vertexAttributes[2] = {};
        vertexAttributes[0].location = 0;
        vertexAttributes[0].buffer_slot = 0;
        vertexAttributes[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
        vertexAttributes[0].offset = 0;

        vertexAttributes[1].location = 1;
        vertexAttributes[1].buffer_slot = 0;
        vertexAttributes[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
        vertexAttributes[1].offset = sizeof(float) * 3;

        SDL_GPUVertexBufferDescription vertexBufferDesc = {};
        vertexBufferDesc.slot = 0;
        vertexBufferDesc.pitch = sizeof(float) * 5;  // 3 (pos) + 2 (texcoord)
        vertexBufferDesc.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
        vertexBufferDesc.instance_step_rate = 0;

        SDL_GPUColorTargetDescription colorTarget = {};
        colorTarget.format = swapchainFormat;
        colorTarget.blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        colorTarget.blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        colorTarget.blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
        colorTarget.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        colorTarget.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        colorTarget.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
        colorTarget.blend_state.color_write_mask = 0xF;
        colorTarget.blend_state.enable_blend = true;
        colorTarget.blend_state.enable_color_write_mask = false;

        SDL_GPUGraphicsPipelineCreateInfo pipelineInfo = {};
        pipelineInfo.vertex_shader = shader->getVertexShader();
        pipelineInfo.fragment_shader = shader->getFragmentShader();

        pipelineInfo.vertex_input_state.vertex_buffer_descriptions = &vertexBufferDesc;
        pipelineInfo.vertex_input_state.num_vertex_buffers = 1;
        pipelineInfo.vertex_input_state.vertex_attributes = vertexAttributes;
        pipelineInfo.vertex_input_state.num_vertex_attributes = 2;

        pipelineInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;

        pipelineInfo.target_info.color_target_descriptions = &colorTarget;
        pipelineInfo.target_info.num_color_targets = 1;
        pipelineInfo.target_info.has_depth_stencil_target = false;

        pipelineInfo.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
        pipelineInfo.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
        pipelineInfo.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;

        pipelineInfo.multisample_state.sample_count = SDL_GPU_SAMPLECOUNT_1;
        pipelineInfo.multisample_state.sample_mask = 0;

        pipeline_ = SDL_CreateGPUGraphicsPipeline(device_, &pipelineInfo);
        if (!pipeline_) {
          spdlog::error("ShapePipeline: Failed to create graphics pipeline: {}", SDL_GetError());
          return false;
        }

        spdlog::info("ShapePipeline: Pipeline created successfully");
        return true;
      }

      /**
       * @brief Bind this pipeline to the active render pass.
       *
       * @param renderPass Active SDL GPU render pass.
       */
      void bind(SDL_GPURenderPass *renderPass) const {
        if (!pipeline_) {
          spdlog::warn("ShapePipeline: Attempted to bind null pipeline");
          return;
        }
        if (!renderPass) {
          spdlog::error("ShapePipeline: Cannot bind pipeline to null render pass");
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
        if (device_ && pipeline_) {
          SDL_ReleaseGPUGraphicsPipeline(device_, pipeline_);
          pipeline_ = nullptr;
        }
      }

    private:
      SDL_GPUDevice           *device_ = nullptr;
      SDL_GPUGraphicsPipeline *pipeline_ = nullptr;
  };
}