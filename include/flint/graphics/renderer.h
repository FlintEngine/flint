// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/camera/camera.h"
#include "flint/core/api.h"
#include "flint/core/asset-loader.h"
#include "flint/graphics/drawable.h"
#include "flint/graphics/pipelines/batch-pipeline.h"
#include "flint/graphics/pipelines/primitives-pipeline.h"
#include "flint/graphics/pipelines/ui-pipeline.h"
#include "flint/graphics/types/color.h"
#include "flint/window/IWindow.h"

#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_render.h>

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace Flint {
  struct FrameData;

  /**
   * @class GPURenderer
   * @brief High-level SDL GPU renderer managing pipeline state, batching, and frame presentation.
   *
   * Owns the SDL GPU device, swapchain lifecycle, and built-in pipeline wrappers (Batch, Primitive,
   * UI).
   *
   * **Standard Frame Execution Lifecycle:**
   * 1. `beginFrame()` — Acquire swapchain texture and initialize GPU command pass.
   * 2. `submit()` — Queue drawables sorted by DrawLayer.
   * 3. `draw()` — Construct RenderQueue, emit draw geometry, drain upload callbacks, and execute
   * batched passes.
   * 4. `endFrame()` — Close render pass, submit command buffer to GPU, and present.
   */
  class GPURenderer {
    public:
      /**
       * @brief Construct the renderer and initialize the underlying GPU device for the window.
       *
       * @param window Target window receiving rendered frames.
       * @param assetLoader Asset loader used to load built-in shader bytecode.
       * @param shaderFormat Active GPU shader format (SPIR-V, MSL, or DXIL).
       */
      FLINT_API explicit GPURenderer(IWindow *window, IAssetLoader &assetLoader,
                                     ShaderFormat shaderFormat);
      FLINT_API virtual ~GPURenderer();

      /**
       * @brief Acquire the next swapchain texture and prepare the initial GPU command buffer.
       *
       * Must be called once per frame prior to any submit() or draw() operations.
       *
       * @return true if swapchain texture acquisition succeeded, false otherwise.
       */
      FLINT_API bool beginFrame();

      /**
       * @brief Execute all queued draw commands in layer and submission order.
       *
       * Performs the multi-stage draw execution:
       * 1. Sorts submitted drawables by DrawLayer.
       * 2. Constructs a transient RenderQueue bound to FrameData and emits draw geometry.
       * 3. Closes the initial pass and uploads geometry/line VBOs and IBOs to GPU memory.
       * 4. Drains all deferred resource upload callbacks (`deferUpload`).
       * 5. Re-opens the render pass and dispatches batched geometry, line, and custom draw runs.
       * 6. Clears commands and resets transient frame data storage.
       */
      FLINT_API void draw(const std::function<void(RenderQueue &)> &overlayEmit = {});
      /**
       * @brief Close active render passes, submit the command buffer to the GPU, and present.
       *
       * Must be called once per frame after draw().
       */
      FLINT_API void endFrame();

      /**
       * @brief Queue a shared Drawable for rendering in the current frame.
       *
       * @param drawable Drawable to render (shared ownership).
       * @param layer Render layer sorting priority; defaults to DrawLayer::Midground.
       */
      FLINT_API void submit(std::shared_ptr<const Drawable> drawable,
                            DrawLayer                       layer = DrawLayer::Midground);

      /**
       * @brief Queue a raw Drawable pointer for rendering in the current frame.
       *
       * @deprecated Use submit(std::shared_ptr<const Drawable>, DrawLayer) instead to prevent
       * dangling references.
       *
       * @param drawable Non-owning pointer to the drawable. Must remain valid through draw().
       * @param layer Render layer sorting priority; defaults to DrawLayer::Midground.
       */
      [[deprecated("Use submit(std::shared_ptr<const Drawable>, DrawLayer) instead.")]]
      FLINT_API void submit(const Drawable *drawable, DrawLayer layer = DrawLayer::Midground);

      /**
       * @brief Set the RGBA clear color applied at the start of each frame.
       * @param color Clear color values.
       */
      FLINT_API void setClearColor(Color color);

      /**
       * @brief Set or override the default rendering viewport.
       * @param viewport Target GPU viewport bounds.
       */
      FLINT_API void setViewport(const SDL_GPUViewport &viewport);

      /**
       * @brief Update the active camera view transform used for batch coordinate projection.
       * @param camera Active world camera.
       */
      FLINT_API void setCamera(const Camera &camera);

      /**
       * @brief Factory method creating a new Shader instance bound to this GPU device.
       * @return std::unique_ptr<Shader> Initialized shader wrapper.
       */
      [[nodiscard]] std::unique_ptr<Shader> createShader() const {
        return std::make_unique<Shader>(m_gpuDevice, m_shaderFormat);
      }

      /**
       * @brief Load raw shader bytecode bytes from the asset loader.
       * @param basePath Base path to shader asset without file extension.
       * @return std::vector<char> Shader binary data buffer.
       */
      [[nodiscard]] FLINT_API std::vector<char> loadShader(const std::string &basePath) const;

      /**
       * @brief Get the full asset path for a shader base name including system format extension.
       * @param basePath Base shader path.
       * @return std::string Resolved shader asset path.
       */
      [[nodiscard]] FLINT_API std::string getShaderPath(const std::string &basePath) const;

      /** @brief Get the active GPU shader format. */
      [[nodiscard]] ShaderFormat getShaderFormat() const {
        return m_shaderFormat;
      }

      /**
       * @brief Return the current frame's active SDL GPU render pass handle.
       *
       * @deprecated During emission (Drawable::emit), no render pass is active because geometry is
       * batched into CPU streams first. Do not query or store this handle during submit/emit
       * passes. Use RenderQueue::custom() to enqueue raw GPU render commands instead.
       */
      [[deprecated("Do not query getRenderPass() during emission. Use RenderQueue::custom() for "
                   "custom GPU draw passes.")]] [[nodiscard]] SDL_GPURenderPass *
      getRenderPass() const {
        return m_renderPass;
      }

      /**
       * @brief Configure GPU swapchain presentation mode for the window.
       * @param mode Desired present mode (VSYNC, IMMEDIATE, or MAILBOX).
       */
      void setGPUPresentMode(SDL_GPUPresentMode mode) {
        if (mode != SDL_GPU_PRESENTMODE_VSYNC &&
            !SDL_WindowSupportsGPUPresentMode(m_gpuDevice, m_sdlWindow, mode)) {
          FLINT_ENGINE_WARN("Present mode {} unsupported, falling back to VSYNC",
                            static_cast<int>(mode));
          mode = SDL_GPU_PRESENTMODE_VSYNC;
        }
        if (!SDL_SetGPUSwapchainParameters(m_gpuDevice, m_sdlWindow,
                                           SDL_GPU_SWAPCHAINCOMPOSITION_SDR, mode)) {
          FLINT_ENGINE_ERROR("SDL_SetGPUSwapchainParameters failed: {}", SDL_GetError());
        }
      }

      /**
       * @brief Return the current frame's active SDL GPU command buffer handle.
       *
       * @deprecated During emission (Drawable::emit), command buffer access is restricted.
       *             Use RenderQueue::deferUpload() for pre-render GPU uploads or
       * RenderQueue::custom() for inline GPU execution callbacks.
       */
      [[deprecated(
          "Do not query getCommandBuffer() during emission. Use RenderQueue::deferUpload() or "
          "RenderQueue::custom().")]] [[nodiscard]] SDL_GPUCommandBuffer *
      getCommandBuffer() const {
        return m_commandBuffer;
      }

      /** @brief Return the camera view rectangle used for the current frame projection. */
      [[nodiscard]] const FloatRect &getCurrentCameraView() const {
        return m_currentCameraView;
      }

      /** @brief Return the native SDL GPU device owned by this renderer. */
      [[nodiscard]] SDL_GPUDevice *getGPUDevice() const {
        return m_gpuDevice;
      }

      /** @brief Return reference to the core asset loader. */
      [[nodiscard]] IAssetLoader &getAssetLoader() const {
        return m_assetLoader;
      }

      /** @brief Return default full-screen viewport bounds. */
      [[nodiscard]] const SDL_GPUViewport &getDefaultViewport() const {
        return m_defaultViewport;
      }

      /** @brief Return legacy SDL_Renderer handle if running alongside an SDL software fallback
       * pass. */
      [[nodiscard]] FLINT_API SDL_Renderer *getSDLRenderer() const;

      /** @brief Return reference to the UI pipeline wrapper. */
      [[nodiscard]] UIPipeline &getUIPipeline() {
        return m_uiPipeline;
      }

      /** @brief Return reference to the primitive point/line pipeline wrapper. */
      [[nodiscard]] PrimitivePipeline &getPrimitivePipeline() {
        return m_primitivePipeline;
      }

      /** @brief Return shared 1x1 fallback white GPU texture handle. */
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
      PrimitivePipeline m_primitivePipeline;

      Color m_clearColor = {0, 0, 0, 255};

      SDL_GPUTexture *m_defaultWhiteTexture = nullptr;
      SDL_GPUSampler *m_defaultSampler = nullptr;
      SDL_GPUViewport m_defaultViewport{};

      IAssetLoader &m_assetLoader;

      std::unique_ptr<FrameData>
          m_frame;  ///< Transient per-frame batch storage and GPU staging handles.

      /**
       * @brief Upload accumulated vertex and index batch buffers to GPU VBO/IBO buffers via
       * transfer staging.
       */
      bool uploadFrameBuffers();

      /**
       * @brief Ensure an SDL GPU buffer has sufficient capacity, growing the buffer allocation if
       * needed.
       *
       * @param buffer Reference to the GPU buffer pointer to allocate or recreate.
       * @param capacity Reference to the tracked byte capacity.
       * @param neededBytes Minimum required byte capacity.
       * @param usage GPU buffer usage flags (Vertex or Index).
       * @param debugName Debug label for memory tracking.
       */
      void ensureBuffer(SDL_GPUBuffer *&buffer, Uint32 &capacity, Uint32 neededBytes,
                        SDL_GPUBufferUsageFlags usage, const char *debugName);

      /**
       * @brief Reset transient CPU-side batch vectors and callbacks in FrameData at frame
       * completion.
       */
      void resetFrameData();

      /**
       * @brief Release owned GPU VBOs, IBOs, and staging buffers during renderer cleanup.
       */
      void destroyFrameBuffers();

      void createDefaultViewport(SDL_GPURenderPass *renderPass);
      bool createDefaultTexture();
      void initializePipelines();
      void cleanupPipelines();
  };

}
