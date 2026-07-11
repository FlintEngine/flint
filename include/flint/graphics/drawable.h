#pragma once

#include "flint/graphics/gpu/gpu-texture.h"
#include "flint/math/types.h"

#include <SDL3/SDL_gpu.h>

#include <memory>

namespace Flint {
  class RenderQueue;
  class GPURenderer;

  /**
   * @brief Abstract interface for any object that can be drawn by the GPU renderer.
   *
   * Concrete drawables (sprites, shapes, particles, etc.) implement draw() to
   * issue the actual GPU commands.  The optional prepareDraw() hook is called
   * before draw() when the renderer needs per-object GPU state to be set up
   * (e.g. binding pipelines or uploading dynamic data).
   */
  class Drawable {
    public:
      /**
       * @brief Issue GPU draw calls for this drawable.
       *
       * @param renderPass  Active SDL GPU render pass.
       * @param commandBuffer         Active command buffer.
       * @param cameraView  World-space rectangle representing the camera's visible area.
       */
      virtual void draw(SDL_GPURenderPass *renderPass, SDL_GPUCommandBuffer *commandBuffer,
                        const FloatRect &cameraView) const = 0;

      /**
       * @brief Optional pre-draw hook for per-object GPU state setup.
       *
       * Called by the renderer before draw().  Override to bind pipelines,
       * push constants, or upload per-object uniform data.
       *
       * @param renderer    The active GPU renderer.
       * @param renderPass  Active SDL GPU render pass.
       */
      virtual void prepareDraw(GPURenderer &renderer, SDL_GPURenderPass *renderPass) const {
      }

      /**
       * @brief Optional upload hook called before the render pass opens.
       *
       * The renderer calls this once per frame in a phase where no render pass
       * is active, so it is safe to open a copy pass on the command buffer.
       * Override in drawables that need to upload dynamic vertex/index data.
       * The default implementation does nothing.
       *
       * @param commandBuffer  The frame's command buffer (no render pass open).
       * @param cameraView     World-space rectangle for the camera's visible area.
       */
      virtual void preUpload(SDL_GPUCommandBuffer *commandBuffer,
                             const FloatRect      &cameraView) const {
      }

      virtual ~Drawable() = default;

      virtual void emit(RenderQueue &queue, const FloatRect &cameraView) const {
      }

      /**
       * @brief Set a custom GPU sampler for this drawable.
       *
       * @param sampler The sampler to use when sampling the bound texture.
       */
      void setSampler(SDL_GPUSampler *sampler) {
        m_gpuSampler = sampler;
      }

      /**
       * @brief Set the sampler from the currently bound GPUTexture.
       *
       * Has no effect if no GPUTexture is set.
       */
      void setSampler() {
        m_gpuSampler = m_gpuTexture ? m_gpuTexture->getSampler() : nullptr;
      }

      /**
       * @brief Clear the sampler binding, leaving it as nullptr.
       */
      void removeSampler() {
        m_gpuSampler = nullptr;
      }

      /**
       * @brief Return the currently bound GPU sampler.
       *
       * @return Pointer to the sampler, or nullptr if none is set.
       */
      SDL_GPUSampler *getSampler() const {
        return m_gpuSampler;
      }

      /**
       * @brief Associate a GPUTexture with this drawable.
       *
       * @param texture Pointer to the texture (not owned by this drawable).
       */
      void setGPUTexture(GPUTexture *texture) {
        m_gpuTexture = texture;
      }

      /**
       * @brief Return the currently associated GPUTexture.
       *
       * @return Pointer to the texture, or nullptr if none is set.
       */
      GPUTexture *getGPUTexture() const {
        return m_gpuTexture;
      }

    protected:
      SDL_GPUSampler *m_gpuSampler = nullptr;
      GPUTexture     *m_gpuTexture = nullptr;
  };

  /**
   * @brief Rendering layer used to control draw order.
   *
   * Commands on lower-valued layers are drawn first (further from the viewer).
   */
  enum class DrawLayer {
    Background = 0, /**< Furthest layer; drawn first. */
    Midground = 1,  /**< Main game-world layer. */
    Foreground = 2, /**< In-world foreground elements. */
    UI = 3          /**< Nearest layer; drawn last (on top of everything). */
  };

  /**
   * @brief Pairs a Drawable with its intended rendering layer.
   *
   * Submitted to GPURenderer::submit() and sorted by layer before drawing.
   */
  struct DrawCommand {
      DrawLayer                       layer;
      std::shared_ptr<const Drawable> drawable;
  };
}