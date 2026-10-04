// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/graphics/pipelines/ui-pipeline.h"

#include "generated/ui_frag_spv.h"
#include "generated/ui_vert_spv.h"
#ifdef __APPLE__
  #include "generated/ui_frag_msl.h"
  #include "generated/ui_vert_msl.h"
#endif

#include <cstring>

namespace Flint {

  bool UIPipeline::initialize(SDL_GPUDevice *device, ShaderFormat shaderFormat,
                              SDL_GPUTextureFormat swapchainFormat) {
    if (!device) {
      FLINT_ENGINE_ERROR("UIPipeline: Null device provided");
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
      vertData = Generated::ui_vert_msl;
      vertSize = strlen(Generated::ui_vert_msl);
      fragData = Generated::ui_frag_msl;
      fragSize = strlen(Generated::ui_frag_msl);
#else
      FLINT_ENGINE_ERROR("UIPipeline: MSL requested but not on Apple platform");
      return false;
#endif
    } else {
      vertData = Generated::ui_vert_spv;
      vertSize = Generated::ui_vert_spv_size;
      fragData = Generated::ui_frag_spv;
      fragSize = Generated::ui_frag_spv_size;
    }

    m_shader = std::make_unique<Shader>(device, shaderFormat);

    if (!m_shader->loadFromMemory(ShaderStage::Vertex, vertData, vertSize, 0, 0, 0, 1)) {
      FLINT_ENGINE_ERROR("UIPipeline: Failed to load vertex shader");
      return false;
    }
    if (!m_shader->loadFromMemory(ShaderStage::Fragment, fragData, fragSize, 1, 0, 0, 1)) {
      FLINT_ENGINE_ERROR("UIPipeline: Failed to load fragment shader");
      return false;
    }

    PipelineConfig config;
    config.colorFormat = swapchainFormat;
    config.enableBlending = true;
    config.srcColorBlend = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
    config.dstColorBlend = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    config.srcAlphaBlend = SDL_GPU_BLENDFACTOR_ONE;
    config.dstAlphaBlend = SDL_GPU_BLENDFACTOR_ZERO;

    if (!Pipeline::initialize(m_shader.get(), config)) {
      FLINT_ENGINE_ERROR("UIPipeline: Failed to create graphics pipeline");
      return false;
    }

    FLINT_ENGINE_INFO("UIPipeline: Initialized successfully");
    return true;
  }

  void UIPipeline::setVertexUniforms(SDL_GPUCommandBuffer   *commandBuffer,
                                     const UIVertexUniforms &uniforms) {
    SDL_PushGPUVertexUniformData(commandBuffer, 0, &uniforms, sizeof(UIVertexUniforms));
  }

  void UIPipeline::setFragmentUniforms(SDL_GPUCommandBuffer     *commandBuffer,
                                       const UIFragmentUniforms &uniforms) {
    SDL_PushGPUFragmentUniformData(commandBuffer, 0, &uniforms, sizeof(UIFragmentUniforms));
  }

  UIVertexUniforms UIPipeline::buildVertexUniforms(float screenWidth, float screenHeight,
                                                   float offsetX, float offsetY) {
    UIVertexUniforms uniforms;
    uniforms.screenSize[0] = screenWidth;
    uniforms.screenSize[1] = screenHeight;
    uniforms.offset[0] = offsetX;
    uniforms.offset[1] = offsetY;
    return uniforms;
  }

  UIFragmentUniforms UIPipeline::buildFragmentUniforms(float r, float g, float b, float a) {
    UIFragmentUniforms uniforms;
    uniforms.color[0] = r;
    uniforms.color[1] = g;
    uniforms.color[2] = b;
    uniforms.color[3] = a;
    return uniforms;
  }

  void UIPipeline::cleanup() {
    m_shader.reset();
    inherited::cleanup();
  }
}
