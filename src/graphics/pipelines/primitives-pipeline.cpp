// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/graphics/pipelines/primitives-pipeline.h"

#include "generated/primitive_frag_spv.h"
#include "generated/primitive_vert_spv.h"
#ifdef __APPLE__
  #include "generated/primitive_frag_msl.h"
  #include "generated/primitive_vert_msl.h"
#endif
#include <cstring>

bool Flint::PrimitivePipeline::initialize(SDL_GPUDevice *device, ShaderFormat shaderFormat,
                                          SDL_GPUTextureFormat swapchainFormat) {
  if (!device) {
    FLINT_ENGINE_ERROR("PrimitivePipeline: Null device provided");
    return false;
  }
  this->m_device = device;
  cleanup();

  const void *vertData = nullptr;
  size_t      vertSize = 0;
  const void *fragData = nullptr;
  size_t      fragSize = 0;

  if (shaderFormat == ShaderFormat::MSL) {
#ifdef __APPLE__
    vertData = Generated::primitive_vert_msl;
    vertSize = strlen(Generated::primitive_vert_msl);
    fragData = Generated::primitive_frag_msl;
    fragSize = strlen(Generated::primitive_frag_msl);
#else
    FLINT_ENGINE_ERROR("PrimitivesPipeline: MSL requested but not on Apple platform");
    return false;
#endif
  } else {
    vertData = Generated::primitive_vert_spv;
    vertSize = Generated::primitive_vert_spv_size;
    fragData = Generated::primitive_frag_spv;
    fragSize = Generated::primitive_frag_spv_size;
  }

  m_shader = std::make_unique<Shader>(device, shaderFormat);

  if (!m_shader->loadFromMemory(ShaderStage::Vertex, vertData, vertSize)) {
    FLINT_ENGINE_ERROR("PrimitivesPipeline: Failed to load vertex shader");
    return false;
  }
  if (!m_shader->loadFromMemory(ShaderStage::Fragment, fragData, fragSize)) {
    FLINT_ENGINE_ERROR("PrimitivesPipeline: Failed to load fragment shader");
    return false;
  }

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
  pipelineInfo.vertex_shader = m_shader->getVertexShader();
  pipelineInfo.fragment_shader = m_shader->getFragmentShader();
  pipelineInfo.vertex_input_state = vertexInput;
  pipelineInfo.target_info = targetInfo;

  pipelineInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_LINELIST;
  linePipeline = SDL_CreateGPUGraphicsPipeline(device, &pipelineInfo);
  if (!linePipeline) {
    FLINT_ENGINE_ERROR("PrimitivePipeline: Failed to create line pipeline: {}", SDL_GetError());
    return false;
  }

  pipelineInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_LINESTRIP;
  lineStripPipeline = SDL_CreateGPUGraphicsPipeline(device, &pipelineInfo);
  if (!lineStripPipeline) {
    FLINT_ENGINE_ERROR("PrimitivePipeline: Failed to create line strip pipeline: {}",
                       SDL_GetError());
    cleanup();
    return false;
  }

  pipelineInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_POINTLIST;
  pointPipeline = SDL_CreateGPUGraphicsPipeline(device, &pipelineInfo);
  if (!pointPipeline) {
    FLINT_ENGINE_ERROR("PrimitivePipeline: Failed to create point pipeline: {}", SDL_GetError());
    cleanup();
    return false;
  }

  FLINT_ENGINE_INFO("PrimitivePipeline: Initialized (lines, line strips, points)");
  return true;
}
