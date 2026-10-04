// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/graphics/pipelines/batch-pipeline.h"

#include "generated/batch_frag_spv.h"
#include "generated/batch_vert_spv.h"

#include "flint/graphics/types/batch-vertex.h"
#ifdef __APPLE__
  #include "generated/batch_frag_msl.h"
  #include "generated/batch_vert_msl.h"
#endif
#include <cstring>

namespace Flint {

  bool BatchPipeline::initialize(SDL_GPUDevice *device, ShaderFormat shaderFormat,
                                 SDL_GPUTextureFormat swapchainFormat) {
    if (!device) {
      FLINT_ENGINE_ERROR("BatchPipeline: Null device provided");
      return false;
    }
    m_device = device;
    cleanup();

    const void *vertData = nullptr;
    size_t      vertSize = 0;
    const void *fragData = nullptr;
    size_t      fragSize = 0;

    if (shaderFormat == ShaderFormat::MSL) {
#ifdef __APPLE__
      vertData = Generated::batch_vert_msl;
      vertSize = strlen(Generated::batch_vert_msl);
      fragData = Generated::batch_frag_msl;
      fragSize = strlen(Generated::batch_frag_msl);
#else
      FLINT_ENGINE_ERROR("BatchPipeline: MSL requested but not on Apple platform");
      return false;
#endif
    } else {
      vertData = Generated::batch_vert_spv;
      vertSize = Generated::batch_vert_spv_size;
      fragData = Generated::batch_frag_spv;
      fragSize = Generated::batch_frag_spv_size;
    }

    m_batchShader = std::make_unique<Shader>(device, shaderFormat);

    if (!m_batchShader->loadFromMemory(ShaderStage::Vertex, vertData, vertSize, 0, 0, 0, 1)) {
      FLINT_ENGINE_ERROR("BatchPipeline: Failed to load vertex shader");
      return false;
    }
    if (!m_batchShader->loadFromMemory(ShaderStage::Fragment, fragData, fragSize, 1, 0, 0, 0)) {
      FLINT_ENGINE_ERROR("BatchPipeline: Failed to load fragment shader");
      return false;
    }

    PipelineConfig config;
    config.vertexStride = sizeof(BatchVertex);
    config.colorFormat = swapchainFormat;
    config.enableBlending = true;

    config.srcColorBlend = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
    config.dstColorBlend = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    config.srcAlphaBlend = SDL_GPU_BLENDFACTOR_ONE;
    config.dstAlphaBlend = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;

    if (!Pipeline::initialize(m_batchShader.get(), config)) {
      FLINT_ENGINE_ERROR("BatchPipeline: Failed to create graphics pipeline");
      return false;
    }

    FLINT_ENGINE_INFO("BatchPipeline: Initialized successfully");
    return true;
  }

  bool BatchPipeline::configurePipeline(SDL_GPUGraphicsPipelineCreateInfo &pipelineInfo) {
    m_attributes[0].location = 0;
    m_attributes[0].buffer_slot = 0;
    m_attributes[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
    m_attributes[0].offset = offsetof(BatchVertex, position);

    m_attributes[1].location = 1;
    m_attributes[1].buffer_slot = 0;
    m_attributes[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
    m_attributes[1].offset = offsetof(BatchVertex, uv);

    m_attributes[2].location = 2;
    m_attributes[2].buffer_slot = 0;
    m_attributes[2].format = SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM;
    m_attributes[2].offset = offsetof(BatchVertex, color);

    m_attributes[3].location = 3;
    m_attributes[3].buffer_slot = 0;
    m_attributes[3].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
    m_attributes[3].offset = offsetof(BatchVertex, shapeParams);

    pipelineInfo.vertex_input_state.vertex_attributes = m_attributes;
    pipelineInfo.vertex_input_state.num_vertex_attributes = 4;

    return true;
  }
}
