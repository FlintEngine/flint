#pragma once

#include "pipelines/batch-pipeline.h"

#include "flint/camera/camera.h"
#include "flint/core/asset-loader.h"
#include "flint/graphics/drawable.h"
#include "flint/graphics/pipelines/primitives-pipeline.h"
#include "flint/graphics/pipelines/shape-pipeline.h"
#include "flint/graphics/pipelines/sprite-pipeline.h"
#include "flint/graphics/pipelines/ui-pipeline.h"
#include "flint/graphics/types/color.h"
#include "flint/window/IWindow.h"

#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_render.h>

#include <memory>
#include <vector>

namespace Flint {
  /**
   * @brief High-level SDL GPU renderer.
   *
   * Owns the SDL GPU device, swap-chain management, and the three built-in
   * pipelines (sprite, shape, primitive).  Each frame follows the pattern:
   *   1. beginFrame()  – acquire swap texture and open a render pass.
   *   2. submit()      – queue draw commands sorted by DrawLayer.
   *   3. draw()        – execute all queued commands.
   *   4. endFrame()    – close the render pass and present.
   */
  class GPURenderer {
    public:
      /**
       * @brief Construct the renderer and initialize the GPU device for @p win.
       *
       * Loads built-in shaders via @p assetLoader and initializes all pipelines.
       *
       * @param window         The window that receives rendered frames.
       * @param assetLoader Asset loader used to load built-in shader files.
       * @param shaderFormat Format used for loading shaders
       */
      explicit GPURenderer(IWindow *window, IAssetLoader &assetLoader, ShaderFormat shaderFormat);
      virtual ~GPURenderer();

      /**
       * @brief Acquire the next swap-chain texture and begin the render pass.
       *
       * Must be called once per frame before any submit() or draw() calls.
       *
       * @return true if a swap texture was acquired and the pass was opened successfully.
       */
      bool beginFrame();

      /**
       * @brief Execute all queued draw commands in layer order.
       *
       * Iterates DrawLayer::Background through DrawLayer::UI, dispatching
       * each submitted Drawable to its appropriate pipeline.
       */
      void draw();

      /**
       * @brief Close the render pass, submit commands, and present the frame.
       *
       * Must be called once per frame after draw().
       */
      void endFrame();

      /**
       * @brief Queue a shared Drawable for rendering in the current frame.
       *
       * @param drawable Drawable to render (shared ownership).
       * @param layer    Render layer; defaults to Midground.
       */
      void submit(std::shared_ptr<const Drawable> drawable, DrawLayer layer = DrawLayer::Midground);

      /**
       * @brief Queue a raw Drawable pointer for rendering in the current frame.
       *
       * @deprecated Use submit(std::shared_ptr<const Drawable>, DrawLayer) instead.
       *
       * The caller retains ownership; the pointer must remain valid until draw() returns.
       *
       * @param drawable Non-owning pointer to the drawable.
       * @param layer    Render layer; defaults to Midground.
       */
      [[deprecated("Use submit(std::shared_ptr<const Drawable>, DrawLayer) instead.")]]
      void submit(const Drawable *drawable, DrawLayer layer = DrawLayer::Midground);

      /**
       * @brief Set the color used to clear the render target at the start of each frame.
       *
       * @param color RGBA clear color.
       */
      void setClearColor(Color color);

      /**
       * @brief Override the default full-screen viewport.
       *
       * @param viewport SDL GPU viewport rect to apply at the start of each pass.
       */
      void setViewport(const SDL_GPUViewport &viewport);

      /**
       * @brief Override the default full-screen viewport.
       *
       * @param viewport SDL GPU viewport rect to apply at the start of each pass.
       */
      void setCamera(const Camera &camera);

      std::unique_ptr<Shader> createShader() const {
        return std::make_unique<Shader>(m_gpuDevice, m_shaderFormat);
      }

      std::vector<char> loadShader(const std::string &basePath) const;

      std::string getShaderPath(const std::string &basePath) const;

      ShaderFormat getShaderFormat() const {
        return m_shaderFormat;
      }

      /**
       * @brief Return the current frame's render pass.
       *
       * Valid only between beginFrame() and endFrame().
       */
      SDL_GPURenderPass *getRenderPass() const {
        return m_renderPass;
      }

      /**
       * @brief Sets the GPU swapchain present mode for the window.
       * @param mode Desired present mode: VSYNC, IMMEDIATE, or MAILBOX.
       * @note Falls back to VSYNC if the requested mode is unsupported
       *       on the current system.
       */
      void setGPUPresentMode(SDL_GPUPresentMode mode) {
        if (mode != SDL_GPU_PRESENTMODE_VSYNC &&
            !SDL_WindowSupportsGPUPresentMode(m_gpuDevice, m_sdlWindow, mode)) {
          spdlog::warn("Present mode {} unsupported, falling back to VSYNC",
                       static_cast<int>(mode));
          mode = SDL_GPU_PRESENTMODE_VSYNC;
        }
        if (!SDL_SetGPUSwapchainParameters(m_gpuDevice, m_sdlWindow,
                                           SDL_GPU_SWAPCHAINCOMPOSITION_SDR, mode)) {
          spdlog::error("SDL_SetGPUSwapchainParameters failed: {}", SDL_GetError());
        }
      }

      /**
       * @brief Return the current frame's command buffer.
       *
       * Valid only between beginFrame() and endFrame().
       */
      SDL_GPUCommandBuffer *getCommandBuffer() const {
        return m_commandBuffer;
      }

      /**
       * @brief Return the camera view rect used for the current frame.
       */
      const FloatRect &getCurrentCameraView() const {
        return m_currentCameraView;
      }

      /**
       * @brief Return the SDL GPU device owned by this renderer.
       */
      SDL_GPUDevice *getGPUDevice() const {
        return m_gpuDevice;
      }

      /** @brief Return the asset loader (used by UICanvas for font loading). */
      IAssetLoader &getAssetLoader() const {
        return m_assetLoader;
      }

      /**
       * @brief Return the default full-screen viewport.
       */
      const SDL_GPUViewport &getDefaultViewport() const {
        return m_defaultViewport;
      }

      /**
       * @brief Return the SDL_Renderer used for SDL2-style draw calls (if any).
       *
       * May be nullptr on platforms that do not use an SDL_Renderer alongside
       * the GPU device.
       */
      SDL_Renderer *getSDLRenderer() const;

      /** @brief Return a reference to the UI pipeline. **/
      UIPipeline &getUIPipeline() {
        return m_uiPipeline;
      }

      /** @brief Return a reference to the sprite pipeline. */
      SpritePipeline &getSpritePipeline() {
        return m_spritePipeline;
      }

      /** @brief Return a reference to the shape pipeline. */
      ShapePipeline &getShapePipeline() {
        return m_shapePipeline;
      }

      /** @brief Return a reference to the primitive pipeline. */
      PrimitivePipeline &getPrimitivePipeline() {
        return m_primitivePipeline;
      }

      [[nodiscard]] SDL_GPUTexture *getWhiteTexture() {
        return m_defaultWhiteTexture;
      }

    private:
      IWindow              *m_iWindow = nullptr;
      SDL_Window           *m_sdlWindow = nullptr;
      ShaderFormat          m_shaderFormat;
      SDL_GPURenderPass    *m_renderPass = nullptr;
      SDL_GPUDevice        *m_gpuDevice = nullptr;
      SDL_GPUCommandBuffer *m_commandBuffer = nullptr;
      SDL_GPUTexture       *m_swapTexture = nullptr;
      Uint32                m_swapWidth = 0, m_swapHeight = 0;

      std::vector<DrawCommand> m_commands;
      FloatRect                m_currentCameraView = FloatRect({0, 0}, {320, 180});

      UIPipeline        m_uiPipeline;
      BatchPipeline     m_batchPipeline;
      SpritePipeline    m_spritePipeline;
      ShapePipeline     m_shapePipeline;
      PrimitivePipeline m_primitivePipeline;

      Color m_clearColor = {0, 0, 0, 255};

      SDL_GPUTexture *m_defaultWhiteTexture = nullptr;
      SDL_GPUSampler *m_defaultSampler = nullptr;
      SDL_GPUViewport m_defaultViewport{};

      IAssetLoader &m_assetLoader;

      struct FrameData;
      std::unique_ptr<FrameData> m_frame;

      void uploadFrameBuffers();
      void ensureBuffer(SDL_GPUBuffer *&buffer, Uint32 &capacity, Uint32 neededBytes,
                        SDL_GPUBufferUsageFlags usage, const char *debugName);

      void resetFrameData();
      void destroyFrameBuffers();

      void createDefaultViewport(SDL_GPURenderPass *renderPass);
      void createDefaultTexture();
      void initializePipelines();
      void cleanupPipelines();
  };

}