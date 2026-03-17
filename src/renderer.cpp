#include <spdlog/spdlog.h>

#include <algorithm>
#include <stdexcept>

#include <SDL3/SDL_log.h>
#include <SDL3/SDL_video.h>
#include <flint/graphics/circle-shape.h>
#include <flint/graphics/gpu/gpu-cast.h>
#include <flint/graphics/quad-vertex-buffer.h>
#include <flint/graphics/rectangle-shape.h>
#include <flint/graphics/renderer.h>
#include <flint/graphics/shaders.h>

namespace Flint {

  GPURenderer::GPURenderer(IWindow *window, IAssetLoader &assetLoader, ShaderFormat shaderFormat)
    : m_iWindow(window),
      m_assetLoader(assetLoader),
      m_sdlWindow(static_cast<SDL_Window *>(window->getNativeHandle())),
      m_shaderFormat(shaderFormat) {
#ifdef __APPLE__
    SDL_GPUShaderFormat shaderFormats = SDL_GPU_SHADERFORMAT_MSL;
#else
    SDL_GPUShaderFormat shaderFormats = SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_MSL |
                                        SDL_GPU_SHADERFORMAT_DXIL;
#endif

#ifdef DEBUG
    m_gpuDevice = SDL_CreateGPUDevice(shaderFormats, true, nullptr);
#else
    m_gpuDevice = SDL_CreateGPUDevice(shaderFormats, false, nullptr);
#endif

    if (!m_sdlWindow) {
      spdlog::error("Failed to get SDL_Window from IWindow", SDL_GetError());
      throw std::runtime_error("Invalid window handle");
    }
    if (!m_gpuDevice) {
      spdlog::error("Failed to create GPU device", SDL_GetError());
      throw std::runtime_error(SDL_GetError());
    }
    if (!SDL_ClaimWindowForGPUDevice(m_gpuDevice, m_sdlWindow)) {
      spdlog::error("Failed to claim window for GPU device: {}", SDL_GetError());
      throw std::runtime_error(SDL_GetError());
    }
    GPUWindowCast::setGPUDevice(m_iWindow, m_gpuDevice);
    initializePipelines();
  }

  GPURenderer::~GPURenderer() {
    if (m_gpuDevice) {
      if (SDL_WaitForGPUIdle(m_gpuDevice)) {
        cleanupPipelines();
        SDL_ReleaseWindowFromGPUDevice(m_gpuDevice, m_sdlWindow);
        SDL_ClearError();
        SDL_DestroyGPUDevice(m_gpuDevice);
        if (SDL_GetError()[0] != '\0') {
          spdlog::error("Error destroying GPU device: {}", SDL_GetError());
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

    SDL_GPUColorTargetInfo ct{};
    ct.texture = m_swapTexture;
    ct.load_op = SDL_GPU_LOADOP_CLEAR;
    ct.store_op = SDL_GPU_STOREOP_STORE;
    ct.clear_color = {m_clearColor.r / 255.f, m_clearColor.g / 255.f, m_clearColor.b / 255.f,
                      m_clearColor.a / 255.f};

    m_renderPass = SDL_BeginGPURenderPass(m_commandBuffer, &ct, 1, nullptr);
    if (!m_renderPass) {
      SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "BeginGPURenderPass failed: %s", SDL_GetError());
      SDL_CancelGPUCommandBuffer(m_commandBuffer);
      m_commandBuffer = nullptr;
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
      spdlog::warn("Using deprecated raw pointer submit() method - this can lead to crashes");
      warningLogged = true;
    }
    if (drawable) {
      auto                            dummy = std::make_shared<int>(1);
      std::shared_ptr<const Drawable> ptr(dummy, drawable);
      m_commands.push_back({layer, std::move(ptr)});
    }
  }

  void GPURenderer::draw() {
    m_commands.erase(std::remove_if(m_commands.begin(), m_commands.end(),
                                    [](const DrawCommand &cmd) { return cmd.drawable == nullptr; }),
                     m_commands.end());

    std::ranges::sort(m_commands, [](const DrawCommand &a, const DrawCommand &b) {
      return static_cast<int>(a.layer) < static_cast<int>(b.layer);
    });

    for (auto &command : m_commands) {
      command.drawable->prepareDraw(*this, m_renderPass);
      command.drawable->draw(m_renderPass, m_commandBuffer, m_currentCameraView);
    }
    m_commands.clear();
  }

  void GPURenderer::endFrame() {
    SDL_EndGPURenderPass(m_renderPass);
    SDL_SubmitGPUCommandBuffer(m_commandBuffer);
    m_commandBuffer = nullptr;
    m_renderPass = nullptr;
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
    m_currentCameraView = FloatRect({camera.getViewRect().x, camera.getViewRect().y},
                                    {camera.getViewRect().w, camera.getViewRect().h});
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

  void GPURenderer::createDefaultViewport(SDL_GPURenderPass *renderPass) {
    if (m_defaultViewport.w > 0 && m_defaultViewport.h > 0) {
      SDL_SetGPUViewport(renderPass, &m_defaultViewport);
    } else {
      m_defaultViewport.x = 0;
      m_defaultViewport.y = 0;
      m_defaultViewport.w = static_cast<float>(m_swapWidth);
      m_defaultViewport.h = static_cast<float>(m_swapHeight);
      m_defaultViewport.min_depth = 0.0f;
      m_defaultViewport.max_depth = 1.0f;
      SDL_SetGPUViewport(renderPass, &m_defaultViewport);
    }
  }

  void GPURenderer::createDefaultTexture() {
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
      spdlog::error("Failed to create default white texture");
      return;
    }

    SDL_GPUTransferBufferCreateInfo transferBufferInfo = {};
    transferBufferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    transferBufferInfo.size = 4;

    SDL_GPUTransferBuffer *transferBuffer = SDL_CreateGPUTransferBuffer(m_gpuDevice,
                                                                        &transferBufferInfo);
    if (!transferBuffer) {
      spdlog::error("Failed to create transfer buffer for default texture");
      return;
    }

    void *data = SDL_MapGPUTransferBuffer(m_gpuDevice, transferBuffer, false);
    if (data) {
      unsigned char white[4] = {255, 255, 255, 255};
      memcpy(data, white, 4);
      SDL_UnmapGPUTransferBuffer(m_gpuDevice, transferBuffer);
    }

    SDL_GPUCommandBuffer *uploadCmd = SDL_AcquireGPUCommandBuffer(m_gpuDevice);
    SDL_GPUCopyPass      *copyPass = SDL_BeginGPUCopyPass(uploadCmd);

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
    SDL_WaitForGPUIdle(m_gpuDevice);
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
      spdlog::error("Failed to create default sampler");
      return;
    }

    CircleShape::setDefaultWhiteTexture(m_defaultWhiteTexture, m_defaultSampler);
    RectangleShape::setDefaultWhiteTexture(m_defaultWhiteTexture, m_defaultSampler);
  }

  void GPURenderer::initializePipelines() {
    spdlog::info("Initializing GPU pipelines...");
    createDefaultTexture();

    SDL_GPUTextureFormat swapchainFormat = SDL_GetGPUSwapchainTextureFormat(m_gpuDevice,
                                                                            m_sdlWindow);

    try {
      auto spriteVertData = loadShader("shaders/sprite.vert");
      auto spriteFragData = loadShader("shaders/sprite.frag");

      m_spriteShader = std::make_unique<Shader>(m_gpuDevice, m_shaderFormat);
      if (!m_spriteShader->loadFromMemory(ShaderStage::Vertex, spriteVertData.data(),
                                          spriteVertData.size(), 0, 0, 0, 1)) {
        spdlog::error("Failed to load sprite vertex shader");
        return;
      }
      if (!m_spriteShader->loadFromMemory(ShaderStage::Fragment, spriteFragData.data(),
                                          spriteFragData.size(), 1, 0, 0, 1)) {
        spdlog::error("Failed to load sprite fragment shader");
        return;
      }
      if (!m_spritePipeline.initialize(m_gpuDevice, m_spriteShader.get(), swapchainFormat)) {
        spdlog::error("Failed to initialize sprite pipeline");
      } else {
        spdlog::info("Sprite pipeline initialized successfully");
      }

      auto shapeVertPath = getShaderPath("shaders/shape.vert");
      auto shapeFragPath = getShaderPath("shaders/shape.frag");
      auto shapeVertData = m_assetLoader.getAsset(shapeVertPath);
      auto shapeFragData = m_assetLoader.getAsset(shapeFragPath);

      m_shapeShader = std::make_unique<Shader>(m_gpuDevice, m_shaderFormat);
      if (!m_shapeShader->loadFromMemory(ShaderStage::Vertex, shapeVertData.data(),
                                         shapeVertData.size(), 0, 0, 0, 1)) {
        spdlog::error("Failed to load shape vertex shader");
        return;
      }
      if (!m_shapeShader->loadFromMemory(ShaderStage::Fragment, shapeFragData.data(),
                                         shapeFragData.size(), 1, 0, 0, 1)) {
        spdlog::error("Failed to load shape fragment shader");
        return;
      }
      if (!m_shapePipeline.initialize(m_gpuDevice, m_shapeShader.get(), swapchainFormat)) {
        spdlog::error("Failed to initialize shape pipeline");
      } else {
        spdlog::info("Shape pipeline initialized successfully");
      }

      auto primitiveVertPath = getShaderPath("shaders/primitive.vert");
      auto primitiveFragPath = getShaderPath("shaders/primitive.frag");
      auto primitiveVertData = m_assetLoader.getAsset(primitiveVertPath);
      auto primitiveFragData = m_assetLoader.getAsset(primitiveFragPath);

      m_primitiveShader = std::make_unique<Shader>(m_gpuDevice, m_shaderFormat);
      if (!m_primitiveShader->loadFromMemory(ShaderStage::Vertex, primitiveVertData.data(),
                                             primitiveVertData.size())) {
        spdlog::error("Failed to load primitive vertex shader");
        return;
      }
      if (!m_primitiveShader->loadFromMemory(ShaderStage::Fragment, primitiveFragData.data(),
                                             primitiveFragData.size())) {
        spdlog::error("Failed to load primitive fragment shader");
        return;
      }
      if (!m_primitivePipeline.initialize(m_gpuDevice, m_primitiveShader.get(), swapchainFormat)) {
        spdlog::error("Failed to initialize primitive pipeline");
      } else {
        spdlog::info("Primitive pipeline initialized successfully");
      }

      if (!QuadVertexBuffer::getInstance().initialize(m_gpuDevice)) {
        spdlog::error("Failed to initialize quad vertex buffer");
      } else {
        spdlog::info("Quad vertex buffer initialized successfully");
      }
    } catch (const std::exception &e) {
      spdlog::error("Failed to load shader bytecode from PAK: {}", e.what());
    }
  }

  void GPURenderer::cleanupPipelines() {
    if (m_defaultWhiteTexture) {
      SDL_ReleaseGPUTexture(m_gpuDevice, m_defaultWhiteTexture);
      m_defaultWhiteTexture = nullptr;
    }
    if (m_defaultSampler) {
      SDL_ReleaseGPUSampler(m_gpuDevice, m_defaultSampler);
      m_defaultSampler = nullptr;
    }
    CircleShape::setDefaultWhiteTexture(nullptr, nullptr);
    RectangleShape::setDefaultWhiteTexture(nullptr, nullptr);

    m_spritePipeline.cleanup();
    m_shapePipeline.cleanup();
    m_primitivePipeline.cleanup();
    if (m_spriteShader) {
      m_spriteShader->cleanup();
    }
    if (m_shapeShader) {
      m_shapeShader->cleanup();
    }
    if (m_primitiveShader) {
      m_primitiveShader->cleanup();
    }
    QuadVertexBuffer::getInstance().cleanup();
  }

}