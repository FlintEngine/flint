// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/graphics/renderer.h"

#include "frame-data.h"

#include "flint/core/log.h"
#include "flint/graphics/build-matrix.h"
#include "flint/graphics/circle-shape.h"
#include "flint/graphics/gpu/gpu-cast.h"
#include "flint/graphics/primitives.h"
#include "flint/graphics/render-queue.h"
#include "flint/graphics/shaders.h"
#include "flint/graphics/types/batch-vertex.h"
#include "flint/math/types.h"

#include <SDL3/SDL_video.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <span>
#include <stdexcept>

namespace Flint {
  namespace {
    Uint32 growSize(Uint32 needed) {
      Uint32 size = 4096;
      while (size < needed) {
        size *= 2;
      }
      return size;
    }
  }

  GPURenderer::GPURenderer(IWindow *window, IAssetLoader &assetLoader, ShaderFormat shaderFormat)
    : m_iWindow(window),
      m_assetLoader(assetLoader),
      m_sdlWindow(static_cast<SDL_Window *>(window->getNativeHandle())),
      m_shaderFormat(shaderFormat),
      m_frame(std::make_unique<FrameData>()) {
#ifdef __APPLE__
    SDL_GPUShaderFormat shaderFormats = SDL_GPU_SHADERFORMAT_MSL;
#else
    SDL_GPUShaderFormat shaderFormats = SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_MSL |
                                        SDL_GPU_SHADERFORMAT_DXIL;
#endif

#ifdef FLINT_DEBUG
    m_gpuDevice = SDL_CreateGPUDevice(shaderFormats, true, nullptr);
#else
    m_gpuDevice = SDL_CreateGPUDevice(shaderFormats, false, nullptr);
#endif

    if (!m_sdlWindow) {
      FLINT_ENGINE_ERROR("Failed to get SDL_Window from IWindow", SDL_GetError());
      throw std::runtime_error("Invalid window handle");
    }
    if (!m_gpuDevice) {
      FLINT_ENGINE_ERROR("Failed to create GPU device", SDL_GetError());
      throw std::runtime_error(SDL_GetError());
    }
    if (!SDL_ClaimWindowForGPUDevice(m_gpuDevice, m_sdlWindow)) {
      FLINT_ENGINE_ERROR("Failed to claim window for GPU device: {}", SDL_GetError());
      throw std::runtime_error(SDL_GetError());
    }
    GPUWindowCast::setGPUDevice(m_iWindow, m_gpuDevice);
    initializePipelines();
  }

  GPURenderer::~GPURenderer() {
    if (m_gpuDevice) {
      if (SDL_WaitForGPUIdle(m_gpuDevice)) {
        destroyFrameBuffers();
        cleanupPipelines();
        SDL_ReleaseWindowFromGPUDevice(m_gpuDevice, m_sdlWindow);
        SDL_ClearError();
        SDL_DestroyGPUDevice(m_gpuDevice);
        if (SDL_GetError()[0] != '\0') {
          FLINT_ENGINE_ERROR("Error destroying GPU device: {}", SDL_GetError());
        }
      }
    }
  }

  bool GPURenderer::beginFrame() {
    m_commandBuffer = SDL_AcquireGPUCommandBuffer(m_gpuDevice);
    if (!m_commandBuffer) {
      return false;
    }
    if (!SDL_WaitAndAcquireGPUSwapchainTexture(m_commandBuffer, m_sdlWindow, &m_swapTexture,
                                               &m_swapWidth, &m_swapHeight)) {
      SDL_CancelGPUCommandBuffer(m_commandBuffer);
      m_commandBuffer = nullptr;
      return false;
    }
    if (m_swapWidth == 0 || m_swapHeight == 0) {
      SDL_CancelGPUCommandBuffer(m_commandBuffer);
      m_commandBuffer = nullptr;
      return false;
    }

    SDL_GPUColorTargetInfo colorTarget{};
    colorTarget.texture = m_swapTexture;
    colorTarget.load_op = SDL_GPU_LOADOP_CLEAR;
    colorTarget.store_op = SDL_GPU_STOREOP_STORE;
    colorTarget.clear_color = {m_clearColor.r / 255.f, m_clearColor.g / 255.f,
                               m_clearColor.b / 255.f, m_clearColor.a / 255.f};

    m_renderPass = SDL_BeginGPURenderPass(m_commandBuffer, &colorTarget, 1, nullptr);

    if (!m_renderPass) {
      FLINT_ENGINE_ERROR("Failed to begin GPU render pass: {}", SDL_GetError());

      SDL_CancelGPUCommandBuffer(m_commandBuffer);

      m_commandBuffer = nullptr;
      m_renderPass = nullptr;

      return false;
    }

    createDefaultViewport(m_renderPass);

    return true;
  }

  void GPURenderer::submit(std::shared_ptr<const Drawable> drawable, DrawLayer layer) {
    m_commands.push_back({layer, std::move(drawable)});
  }

  void GPURenderer::submit(const Drawable *drawable, DrawLayer layer) {
    static bool warningLogged = false;
    if (!warningLogged) {
      FLINT_ENGINE_WARN("Using deprecated raw pointer submit() method - this can lead to crashes");
      warningLogged = true;
    }
    if (drawable) {
      auto                            dummy = std::make_shared<int>(1);
      std::shared_ptr<const Drawable> ptr(dummy, drawable);
      m_commands.push_back({layer, std::move(ptr)});
    }
  }

  void GPURenderer::draw(const std::function<void(RenderQueue &)> &overlayEmit) {
    if (!m_commandBuffer || !m_renderPass) {
      return;
    }
    m_commands.erase(std::remove_if(m_commands.begin(), m_commands.end(),
                                    [](const DrawCommand &cmd) { return cmd.drawable == nullptr; }),
                     m_commands.end());

    std::ranges::stable_sort(m_commands, [](const DrawCommand &a, const DrawCommand &b) {
      return static_cast<int>(a.layer) < static_cast<int>(b.layer);
    });

    m_frame->whiteTexture = m_defaultWhiteTexture;
    m_frame->whiteSampler = m_defaultSampler;

    RenderQueue queue{*m_frame, m_currentCameraView};
    for (auto &cmd : m_commands) {
      cmd.drawable->emit(queue);
    }

    if (overlayEmit) {
      overlayEmit(queue);
    }

    SDL_EndGPURenderPass(m_renderPass);
    m_renderPass = nullptr;

    const bool uploadOk = uploadFrameBuffers();

    for (auto &fn : m_frame->uploadCallbacks) {
      fn(m_commandBuffer);
    }

    SDL_GPUColorTargetInfo ct{};
    ct.texture = m_swapTexture;
    ct.load_op = SDL_GPU_LOADOP_LOAD;
    ct.store_op = SDL_GPU_STOREOP_STORE;
    m_renderPass = SDL_BeginGPURenderPass(m_commandBuffer, &ct, 1, nullptr);

    if (!m_renderPass) {
      FLINT_ENGINE_ERROR("Failed to begin GPU render pass: {}", SDL_GetError());

      SDL_CancelGPUCommandBuffer(m_commandBuffer);

      m_commandBuffer = nullptr;
      m_renderPass = nullptr;
      m_commands.clear();
      resetFrameData();
      return;
    }

    createDefaultViewport(m_renderPass);

    float projection[16];
    buildProjectionMatrix(projection, m_currentCameraView);

    bool geometryStateBound = false;

    for (const auto &run : m_frame->runs) {
      using enum FrameData::Run::Kind;
      switch (run.kind) {
        case Geometry:
          {
            if (!uploadOk) {
              break;
            }
            if (!geometryStateBound) {
              if (!m_batchPipeline.isInitialized()) {
                FLINT_ENGINE_ERROR("Batch pipeline not initialized");
                break;
              }
              m_batchPipeline.bind(m_renderPass);
              SDL_GPUBufferBinding vb = {m_frame->geoVBO, 0};
              SDL_BindGPUVertexBuffers(m_renderPass, 0, &vb, 1);
              SDL_GPUBufferBinding ib = {m_frame->geoIBO, 0};
              SDL_BindGPUIndexBuffer(m_renderPass, &ib, SDL_GPU_INDEXELEMENTSIZE_32BIT);
              SDL_PushGPUVertexUniformData(m_commandBuffer, 0, projection, sizeof(projection));
              geometryStateBound = true;
            }
            SDL_GPUTextureSamplerBinding tsb = {run.texture, run.sampler};
            SDL_BindGPUFragmentSamplers(m_renderPass, 0, &tsb, 1);
            SDL_DrawGPUIndexedPrimitives(m_renderPass, run.indexCount, 1, run.firstIndex, 0, 0);
            break;
          }
        case Lines:
          {
            if (!uploadOk) {
              break;
            }
            m_primitivePipeline.bind(m_renderPass, run.primitiveType);
            SDL_GPUBufferBinding vb = {m_frame->lineVBO, 0};
            SDL_BindGPUVertexBuffers(m_renderPass, 0, &vb, 1);
            SDL_DrawGPUPrimitives(m_renderPass, run.vertexCount, 1, run.firstVertex, 0);
            geometryStateBound = false;
            break;
          }
        case Custom:
          {
            run.customFn(*this, m_renderPass, m_commandBuffer, m_currentCameraView);
            geometryStateBound = false;
            break;
          }
      }
    }

    m_commands.clear();
    resetFrameData();
  }

  void GPURenderer::endFrame() {
    if (m_renderPass) {
      SDL_EndGPURenderPass(m_renderPass);
      m_renderPass = nullptr;
    }
    if (m_commandBuffer) {
      SDL_SubmitGPUCommandBuffer(m_commandBuffer);
      m_commandBuffer = nullptr;
    }
  }

  void GPURenderer::setClearColor(Color color) {
    m_clearColor = color;
  }

  void GPURenderer::setViewport(const SDL_GPUViewport &viewport) {
    if (m_renderPass) {
      SDL_SetGPUViewport(m_renderPass, &viewport);
    }
    m_defaultViewport = viewport;
  }

  void GPURenderer::setCamera(const Camera &camera) {
    const float zoom = camera.getZoom();
    FloatRect   view({camera.getViewRect().x, camera.getViewRect().y},
                     {camera.getViewRect().w, camera.getViewRect().h});
    view.position.x = std::round(view.position.x * zoom) / zoom;
    view.position.y = std::round(view.position.y * zoom) / zoom;
    m_currentCameraView = view;
  }

  std::string GPURenderer::getShaderPath(const std::string &basePath) const {
    return basePath + getShaderExtension(m_shaderFormat);
  }

  std::vector<char> GPURenderer::loadShader(const std::string &basePath) const {
    auto path = getShaderPath(basePath);
    if (!m_assetLoader.hasAsset(path)) {
      throw std::runtime_error("Shader not found: " + path);
    }
    return m_assetLoader.getAsset(path);
  }

  SDL_Renderer *GPURenderer::getSDLRenderer() const {
    return SDL_GetRenderer(static_cast<SDL_Window *>(m_iWindow->getNativeHandle()));
  }

  void GPURenderer::ensureBuffer(SDL_GPUBuffer *&buffer, Uint32 &capacity, Uint32 neededBytes,
                                 SDL_GPUBufferUsageFlags usage, const char *debugName) {
    if (neededBytes == 0) {
      return;
    }
    if (buffer && capacity >= neededBytes) {
      return;
    }
    if (buffer) {
      GPU_RELEASE_BUFFER(m_gpuDevice, buffer);
      buffer = nullptr;
    }
    capacity = growSize(neededBytes);

    SDL_GPUBufferCreateInfo info = {};
    info.usage = usage;
    info.size = capacity;
    buffer = SDL_CreateGPUBuffer(m_gpuDevice, &info);
    if (!buffer) {
      FLINT_ENGINE_ERROR("Failed to create {} ({} bytes): {}", debugName, capacity, SDL_GetError());
      capacity = 0;
      return;
    }
    GPU_TRACK_BUFFER(buffer, debugName);
  }

  bool GPURenderer::uploadFrameBuffers() {
    FrameData &frame = *m_frame;

    const Uint32 geoVertBytes = static_cast<Uint32>(frame.geoVerts.size() * sizeof(BatchVertex));
    const Uint32 geoIdxBytes = static_cast<Uint32>(frame.geoIndices.size() * sizeof(uint32_t));
    const Uint32 lineBytes = static_cast<Uint32>(frame.lineVerts.size() * sizeof(GPULineVertex));
    const Uint32 totalBytes = geoVertBytes + geoIdxBytes + lineBytes;

    if (totalBytes == 0) {
      return true;
    }

    ensureBuffer(frame.geoVBO, frame.geoVBOCapacity, geoVertBytes, SDL_GPU_BUFFERUSAGE_VERTEX,
                 "FrameGeoVBO");
    ensureBuffer(frame.geoIBO, frame.geoIBOCapacity, geoIdxBytes, SDL_GPU_BUFFERUSAGE_INDEX,
                 "FrameGeoIBO");
    ensureBuffer(frame.lineVBO, frame.lineVBOCapacity, lineBytes, SDL_GPU_BUFFERUSAGE_VERTEX,
                 "FrameLineVBO");

    if ((geoVertBytes > 0 && !frame.geoVBO) || (geoIdxBytes > 0 && !frame.geoIBO) ||
        (lineBytes > 0 && !frame.lineVBO)) {
      FLINT_ENGINE_ERROR("Frame GPU buffer allocation failed; skipping geometry this frame");
      return false;
    }

    if (!frame.staging || frame.stagingCapacity < totalBytes) {
      if (frame.staging) {
        SDL_ReleaseGPUTransferBuffer(m_gpuDevice, frame.staging);
      }
      frame.stagingCapacity = growSize(totalBytes);
      SDL_GPUTransferBufferCreateInfo tinfo = {};
      tinfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
      tinfo.size = frame.stagingCapacity;
      frame.staging = SDL_CreateGPUTransferBuffer(m_gpuDevice, &tinfo);
      if (!frame.staging) {
        FLINT_ENGINE_ERROR("Failed to create frame staging buffer: {}", SDL_GetError());
        frame.stagingCapacity = 0;
        return false;
      }
    }

    auto *mapped = static_cast<Uint8 *>(SDL_MapGPUTransferBuffer(m_gpuDevice, frame.staging, true));
    if (!mapped) {
      FLINT_ENGINE_ERROR("Failed to map frame staging buffer: {}", SDL_GetError());
      return false;
    }
    Uint32       offset = 0;
    const Uint32 geoVertOff = offset;
    std::memcpy(mapped + offset, frame.geoVerts.data(), geoVertBytes);
    offset += geoVertBytes;
    const Uint32 geoIdxOff = offset;
    std::memcpy(mapped + offset, frame.geoIndices.data(), geoIdxBytes);
    offset += geoIdxBytes;
    const Uint32 lineOff = offset;
    std::memcpy(mapped + offset, frame.lineVerts.data(), lineBytes);
    SDL_UnmapGPUTransferBuffer(m_gpuDevice, frame.staging);

    SDL_GPUCopyPass *copyPass = SDL_BeginGPUCopyPass(m_commandBuffer);
    if (!copyPass) {
      FLINT_ENGINE_ERROR("Failed to begin GPU copy pass: {}", SDL_GetError());
      return false;
    }

    auto upload = [&](Uint32 srcOff, SDL_GPUBuffer *dst, Uint32 bytes) {
      if (!dst || bytes == 0) {
        return;
      }
      SDL_GPUTransferBufferLocation src = {frame.staging, srcOff};
      SDL_GPUBufferRegion           region = {dst, 0, bytes};
      SDL_UploadToGPUBuffer(copyPass, &src, &region, true);
    };
    upload(geoVertOff, frame.geoVBO, geoVertBytes);
    upload(geoIdxOff, frame.geoIBO, geoIdxBytes);
    upload(lineOff, frame.lineVBO, lineBytes);
    SDL_EndGPUCopyPass(copyPass);

    return true;
  }

  void GPURenderer::resetFrameData() {
    FrameData &frame = *m_frame;
    frame.geoVerts.clear();
    frame.geoIndices.clear();
    frame.lineVerts.clear();
    frame.runs.clear();
    frame.uploadCallbacks.clear();
  }

  void GPURenderer::destroyFrameBuffers() {
    if (!m_frame) {
      return;
    }

    FrameData &frame = *m_frame;

    if (frame.geoVBO) {
      FLINT_ENGINE_INFO("Releasing FrameGeoVBO");
      GPU_RELEASE_BUFFER(m_gpuDevice, frame.geoVBO);
      frame.geoVBO = nullptr;
      frame.geoVBOCapacity = 0;
    }

    if (frame.geoIBO) {
      FLINT_ENGINE_INFO("Releasing FrameGeoIBO");
      GPU_RELEASE_BUFFER(m_gpuDevice, frame.geoIBO);
      frame.geoIBO = nullptr;
      frame.geoIBOCapacity = 0;
    }

    if (frame.lineVBO) {
      FLINT_ENGINE_INFO("Releasing FrameLineVBO");
      GPU_RELEASE_BUFFER(m_gpuDevice, frame.lineVBO);
      frame.lineVBO = nullptr;
      frame.lineVBOCapacity = 0;
    }

    if (frame.staging) {
      FLINT_ENGINE_INFO("Releasing Frame staging transfer buffer");
      SDL_ReleaseGPUTransferBuffer(m_gpuDevice, frame.staging);
      frame.staging = nullptr;
      frame.stagingCapacity = 0;
    }
  }

  void GPURenderer::createDefaultViewport(SDL_GPURenderPass *renderPass) {
    if (m_defaultViewport.w > 0.f && m_defaultViewport.h > 0.f) {
      SDL_SetGPUViewport(renderPass, &m_defaultViewport);
      return;
    }

    SDL_GPUViewport viewport{.x = 0.f,
                             .y = 0.f,
                             .w = static_cast<float>(m_swapWidth),
                             .h = static_cast<float>(m_swapHeight),
                             .min_depth = 0.f,
                             .max_depth = 1.f};

    SDL_SetGPUViewport(renderPass, &viewport);
  }

  bool GPURenderer::createDefaultTexture() {
    SDL_GPUTextureCreateInfo textureInfo = {};
    textureInfo.type = SDL_GPU_TEXTURETYPE_2D;
    textureInfo.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    textureInfo.width = 1;
    textureInfo.height = 1;
    textureInfo.layer_count_or_depth = 1;
    textureInfo.num_levels = 1;
    textureInfo.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;

    m_defaultWhiteTexture = SDL_CreateGPUTexture(m_gpuDevice, &textureInfo);
    if (!m_defaultWhiteTexture) {
      FLINT_ENGINE_ERROR("Failed to create default white texture");
      return false;
    }
    GPU_TRACK_TEXTURE(m_defaultWhiteTexture, "Default White Texture");

    SDL_GPUTransferBufferCreateInfo transferBufferInfo = {};
    transferBufferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    transferBufferInfo.size = 4;

    SDL_GPUTransferBuffer *transferBuffer = SDL_CreateGPUTransferBuffer(m_gpuDevice,
                                                                        &transferBufferInfo);
    if (!transferBuffer) {
      FLINT_ENGINE_ERROR("Failed to create transfer buffer for default texture");
      return false;
    }

    void *data = SDL_MapGPUTransferBuffer(m_gpuDevice, transferBuffer, false);
    if (data) {
      memcpy(data, &Colors::white, 4);
      SDL_UnmapGPUTransferBuffer(m_gpuDevice, transferBuffer);
    }

    SDL_GPUCommandBuffer *uploadCmd = SDL_AcquireGPUCommandBuffer(m_gpuDevice);
    if (!uploadCmd) {
      FLINT_ENGINE_ERROR("Failed to acquire command buffer for default texture");
      SDL_ReleaseGPUTransferBuffer(m_gpuDevice, transferBuffer);
      return false;
    }
    SDL_GPUCopyPass *copyPass = SDL_BeginGPUCopyPass(uploadCmd);
    if (!copyPass) {
      FLINT_ENGINE_ERROR("Failed to begin GPU copy pass: {}", SDL_GetError());
      SDL_CancelGPUCommandBuffer(uploadCmd);
      SDL_ReleaseGPUTransferBuffer(m_gpuDevice, transferBuffer);
      GPU_RELEASE_TEXTURE(m_gpuDevice, m_defaultWhiteTexture);
      m_defaultWhiteTexture = nullptr;
      return false;
    }
    SDL_GPUTextureTransferInfo transferSrc = {};
    transferSrc.transfer_buffer = transferBuffer;
    transferSrc.offset = 0;

    SDL_GPUTextureRegion transferDst = {};
    transferDst.texture = m_defaultWhiteTexture;
    transferDst.w = 1;
    transferDst.h = 1;
    transferDst.d = 1;

    SDL_UploadToGPUTexture(copyPass, &transferSrc, &transferDst, false);
    SDL_EndGPUCopyPass(copyPass);
    SDL_SubmitGPUCommandBuffer(uploadCmd);
    SDL_ReleaseGPUTransferBuffer(m_gpuDevice, transferBuffer);

    SDL_GPUSamplerCreateInfo samplerInfo = {};
    samplerInfo.min_filter = SDL_GPU_FILTER_NEAREST;
    samplerInfo.mag_filter = SDL_GPU_FILTER_NEAREST;
    samplerInfo.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
    samplerInfo.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    samplerInfo.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    samplerInfo.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;

    m_defaultSampler = SDL_CreateGPUSampler(m_gpuDevice, &samplerInfo);
    if (!m_defaultSampler) {
      FLINT_ENGINE_ERROR("Failed to create default sampler");
      return false;
    }

    return true;
  }

  void GPURenderer::initializePipelines() {
    FLINT_ENGINE_INFO("Initializing GPU pipelines...");
    if (!createDefaultTexture()) {
      throw std::runtime_error("Failed to create default texture/sampler");
    }
    SDL_GPUTextureFormat swapchainFormat = SDL_GetGPUSwapchainTextureFormat(m_gpuDevice,
                                                                            m_sdlWindow);

    try {
      if (!m_uiPipeline.initialize(m_gpuDevice, getShaderFormat(), swapchainFormat)) {
        throw std::runtime_error("Failed to initialize UI pipeline");
      }
      FLINT_ENGINE_INFO("UI pipeline initialized successfully");

      if (!m_batchPipeline.initialize(m_gpuDevice, getShaderFormat(), swapchainFormat)) {
        throw std::runtime_error("Failed to initialize batch pipeline");
      }
      FLINT_ENGINE_INFO("Batch pipeline initialized successfully");

      if (!m_primitivePipeline.initialize(m_gpuDevice, getShaderFormat(), swapchainFormat)) {
        throw std::runtime_error("Failed to initialize primitive pipeline");
      }
      FLINT_ENGINE_INFO("Primitive pipeline initialized successfully");

    } catch (const std::exception &e) {
      FLINT_ENGINE_CRITICAL("Critical failure during pipeline initialization setup: {}", e.what());
      throw;
    }
  }

  void GPURenderer::cleanupPipelines() {
    if (m_defaultWhiteTexture) {
      GPU_RELEASE_TEXTURE(m_gpuDevice, m_defaultWhiteTexture);
      m_defaultWhiteTexture = nullptr;
    }
    if (m_defaultSampler) {
      GPU_RELEASE_SAMPLER(m_gpuDevice, m_defaultSampler);
      m_defaultSampler = nullptr;
    }

    m_uiPipeline.cleanup();
    m_batchPipeline.cleanup();
    m_primitivePipeline.cleanup();
  }
}
