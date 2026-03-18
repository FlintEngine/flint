#include "flint/graphics/pipelines/shape-pipeline.h"

#include "generated/shape_frag_spv.h"
#include "generated/shape_vert_spv.h"
#ifdef __APPLE__
  #include "generated/shape_frag_msl.h"
  #include "generated/shape_vert_msl.h"
#endif
#include <cstring>

bool Flint::ShapePipeline::initialize(SDL_GPUDevice *device, ShaderFormat shaderFormat,
                                      SDL_GPUTextureFormat swapchainFormat) {
  if (!device) {
    spdlog::error("ShapePipeline: Null device provided");
    return false;
  }
  device_ = device;
  cleanup();

  const void *vertData = nullptr;
  size_t      vertSize = 0;
  const void *fragData = nullptr;
  size_t      fragSize = 0;

  if (shaderFormat == ShaderFormat::MSL) {
#ifdef __APPLE__
    vertData = Generated::shape_vert_msl;
    vertSize = strlen(Generated::shape_vert_msl);
    fragData = Generated::shape_frag_msl;
    fragSize = strlen(Generated::shape_frag_msl);
#else
    spdlog::error("ShapePipeline: MSL requested but not on Apple platform");
    return false;
#endif
  } else {
    vertData = Generated::shape_vert_spv;
    vertSize = Generated::shape_vert_spv_size;
    fragData = Generated::shape_frag_spv;
    fragSize = Generated::shape_frag_spv_size;
  }

  // ── Load shaders ───────────────────────────────────────────────────
  m_shader = std::make_unique<Shader>(device, shaderFormat);

  if (!m_shader->loadFromMemory(ShaderStage::Vertex, vertData, vertSize, 0, 0, 0, 1)) {
    spdlog::error("ShapePipeline: Failed to load vertex shader");
    return false;
  }
  if (!m_shader->loadFromMemory(ShaderStage::Fragment, fragData, fragSize, 1, 0, 0, 1)) {
    spdlog::error("ShapePipeline: Failed to load fragment shader");
    return false;
  }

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
  pipelineInfo.vertex_shader = m_shader->getVertexShader();
  pipelineInfo.fragment_shader = m_shader->getFragmentShader();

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