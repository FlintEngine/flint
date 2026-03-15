#pragma once
#include "../shaders.h"

#include <spdlog/spdlog.h>

#include <SDL3/SDL_gpu.h>

namespace Flint {
  /**
   * @brief Per-particle vertex push-constant block.
   *
   * Contains a 4×4 model matrix and an RGBA tint color.
   */
  struct ParticlePushConstants {
      float model[16];
      float color[4];
  };

  /**
   * @brief Singleton GPU pipeline for rendering textured particles.
   *
   * Expects a vertex buffer with two float2 attributes:
   * - location 0: xy position
   * - location 1: uv texcoord
   *
   * Alpha blending (src-alpha / one-minus-src-alpha) is always enabled.
   */
  class ParticlePipeline {
    public:
      static ParticlePipeline &getInstance() {
        static ParticlePipeline instance;
        return instance;
      }

      /**
       * @brief Return the global ParticlePipeline instance.
       */
      bool initialize(SDL_GPUDevice *device, Shader *shader) {
        if (!device) {
          spdlog::error("ParticlePipeline: Null device provided");
          return false;
        }

        if (!shader || !shader->getVertexShader() || !shader->getFragmentShader()) {
          spdlog::error("ParticlePipeline: Invalid shader provided");
          return false;
        }

        m_device = device;
        cleanup();

        SDL_GPUVertexBufferDescription vertexBinding = {};
        vertexBinding.slot = 0;
        vertexBinding.pitch = sizeof(float) * 4;
        vertexBinding.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
        vertexBinding.instance_step_rate = 0;

        SDL_GPUVertexAttribute vertexAttributes[2] = {};
        vertexAttributes[0].location = 0;
        vertexAttributes[0].buffer_slot = 0;
        vertexAttributes[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
        vertexAttributes[0].offset = 0;

        vertexAttributes[1].location = 1;
        vertexAttributes[1].buffer_slot = 0;
        vertexAttributes[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
        vertexAttributes[1].offset = sizeof(float) * 2;

        SDL_GPUVertexInputState vertexInputState = {};
        vertexInputState.num_vertex_buffers = 1;
        vertexInputState.vertex_buffer_descriptions = &vertexBinding;
        vertexInputState.num_vertex_attributes = 2;
        vertexInputState.vertex_attributes = vertexAttributes;

        SDL_GPUGraphicsPipelineCreateInfo pipelineCreateInfo = {};
        pipelineCreateInfo.vertex_shader = shader->getVertexShader();
        pipelineCreateInfo.fragment_shader = shader->getFragmentShader();
        pipelineCreateInfo.vertex_input_state = vertexInputState;
        pipelineCreateInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;

        pipelineCreateInfo.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
        pipelineCreateInfo.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
        pipelineCreateInfo.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
        pipelineCreateInfo.rasterizer_state.depth_bias_constant_factor = 0.0f;
        pipelineCreateInfo.rasterizer_state.depth_bias_clamp = 0.0f;
        pipelineCreateInfo.rasterizer_state.depth_bias_slope_factor = 0.0f;
        pipelineCreateInfo.rasterizer_state.enable_depth_bias = false;
        pipelineCreateInfo.rasterizer_state.enable_depth_clip = false;

        pipelineCreateInfo.multisample_state.sample_count = SDL_GPU_SAMPLECOUNT_1;
        pipelineCreateInfo.multisample_state.sample_mask = 0;
        pipelineCreateInfo.multisample_state.enable_mask = false;

        pipelineCreateInfo.depth_stencil_state.enable_depth_test = false;
        pipelineCreateInfo.depth_stencil_state.enable_depth_write = false;
        pipelineCreateInfo.depth_stencil_state.enable_stencil_test = false;
        pipelineCreateInfo.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_ALWAYS;

        SDL_GPUColorTargetDescription colorTarget = {};
        colorTarget.format = SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;
        colorTarget.blend_state.enable_blend = true;
        colorTarget.blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        colorTarget.blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        colorTarget.blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
        colorTarget.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        colorTarget.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        colorTarget.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
        colorTarget.blend_state.color_write_mask = 0xF;

        pipelineCreateInfo.target_info.num_color_targets = 1;
        pipelineCreateInfo.target_info.color_target_descriptions = &colorTarget;
        pipelineCreateInfo.target_info.depth_stencil_format = SDL_GPU_TEXTUREFORMAT_INVALID;
        pipelineCreateInfo.target_info.has_depth_stencil_target = false;

        pipelineCreateInfo.props = 0;

        m_pipeline = SDL_CreateGPUGraphicsPipeline(m_device, &pipelineCreateInfo);
        if (!m_pipeline) {
          spdlog::error("ParticlePipeline: Failed to create graphics pipeline: {}", SDL_GetError());
          return false;
        }

        spdlog::info("ParticlePipeline: Pipeline created successfully");
        return true;
      }

      void bind(SDL_GPURenderPass *renderPass) {
        if (!m_pipeline) {
          spdlog::warn("ParticlePipeline: Attempted to bind null pipeline");
          return;
        }
        if (!renderPass) {
          spdlog::error("ParticlePipeline: Cannot bind pipeline to null render pass");
          return;
        }
        SDL_BindGPUGraphicsPipeline(renderPass, m_pipeline);
      }

      void pushUniforms(SDL_GPUCommandBuffer        *commandBuffer,
                        const ParticlePushConstants &uniforms) {
        if (!commandBuffer) {
          spdlog::error("ParticlePipeline: Cannot push uniforms to null command buffer");
          return;
        }
        SDL_PushGPUVertexUniformData(commandBuffer, 0, &uniforms, sizeof(ParticlePushConstants));
      }

      void bindTexture(SDL_GPURenderPass *renderPass, SDL_GPUTexture *texture,
                       SDL_GPUSampler *sampler) {
        if (!renderPass) {
          spdlog::error("ParticlePipeline: Cannot bind texture to null render pass");
          return;
        }

        SDL_GPUTextureSamplerBinding binding = {};
        binding.texture = texture;
        binding.sampler = sampler;

        SDL_BindGPUFragmentSamplers(renderPass, 0, &binding, 1);
      }

      SDL_GPUGraphicsPipeline *getPipeline() const {
        return m_pipeline;
      }

      bool isInitialized() const {
        return m_pipeline != nullptr;
      }

      ~ParticlePipeline() {
        cleanup();
      }

    private:
      ParticlePipeline() = default;
      ParticlePipeline(const ParticlePipeline &) = delete;
      ParticlePipeline &operator=(const ParticlePipeline &) = delete;

      void cleanup() {
        if (m_device && m_pipeline) {
          SDL_ReleaseGPUGraphicsPipeline(m_device, m_pipeline);
          m_pipeline = nullptr;
        }
      }

      SDL_GPUDevice           *m_device = nullptr;
      SDL_GPUGraphicsPipeline *m_pipeline = nullptr;
  };
}