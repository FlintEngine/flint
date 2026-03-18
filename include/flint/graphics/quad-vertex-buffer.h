#pragma once
#include "flint/graphics/gpu/gpu-tracker.h"

#include <spdlog/spdlog.h>

#include <SDL3/SDL_gpu.h>

namespace Flint {
  /**
   * @brief Singleton GPU vertex buffer containing a unit quad (two triangles).
   *
   * Uploads a fixed set of 6 vertices covering the unit square [0,1]×[0,1]
   * with (x, y, z=0, u, v) layout.  All sprite and shape draw calls bind this
   * shared buffer and rely on the model matrix to scale/position the quad.
   *
   * Must be initialized once with initialize() before any draw calls are made.
   */
  class QuadVertexBuffer {
    public:
      /**
       * @brief Return the global QuadVertexBuffer singleton.
       */
      static QuadVertexBuffer &getInstance() {
        static QuadVertexBuffer instance;
        return instance;
      }

      /**
       * @brief Upload the unit quad to the GPU.
       *
       * Safe to call multiple times; subsequent calls are no-ops if already
       * initialized.
       *
       * @param device SDL GPU device to use for buffer creation.
       * @return true on success.
       */
      bool initialize(SDL_GPUDevice *device) {
        if (m_buffer) {
          return true;
        }

        m_device = device;

        float vertices[] = {
            // Triangle 1 - (x, y, z, u, v)
            0.0f, 0.0f, 0.0f, 0.0f, 0.0f,  // Top-left
            1.0f, 0.0f, 0.0f, 1.0f, 0.0f,  // Top-right
            0.0f, 1.0f, 0.0f, 0.0f, 1.0f,  // Bottom-left

            // Triangle 2
            1.0f, 0.0f, 0.0f, 1.0f, 0.0f,  // Top-right
            1.0f, 1.0f, 0.0f, 1.0f, 1.0f,  // Bottom-right
            0.0f, 1.0f, 0.0f, 0.0f, 1.0f   // Bottom-left
        };

        SDL_GPUTransferBufferCreateInfo transferInfo = {};
        transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        transferInfo.size = sizeof(vertices);

        SDL_GPUTransferBuffer *transferBuffer = SDL_CreateGPUTransferBuffer(m_device,
                                                                            &transferInfo);
        if (!transferBuffer) {
          spdlog::error("Failed to create transfer buffer for quad vertices");
          return false;
        }

        void *mapped = SDL_MapGPUTransferBuffer(m_device, transferBuffer, false);
        if (mapped) {
          memcpy(mapped, vertices, sizeof(vertices));
          SDL_UnmapGPUTransferBuffer(m_device, transferBuffer);
        } else {
          SDL_ReleaseGPUTransferBuffer(m_device, transferBuffer);
          spdlog::error("Failed to map transfer buffer");
          return false;
        }

        SDL_GPUBufferCreateInfo bufferInfo = {};
        bufferInfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
        bufferInfo.size = sizeof(vertices);

        m_buffer = SDL_CreateGPUBuffer(m_device, &bufferInfo);
        if (!m_buffer) {
          SDL_ReleaseGPUTransferBuffer(m_device, transferBuffer);
          spdlog::error("Failed to create GPU vertex buffer");
          return false;
        }
        GPU_TRACK_BUFFER(m_buffer, "QuadVertexBuffer");

        SDL_GPUCommandBuffer *uploadCmd = SDL_AcquireGPUCommandBuffer(m_device);
        SDL_GPUCopyPass      *copyPass = SDL_BeginGPUCopyPass(uploadCmd);

        SDL_GPUTransferBufferLocation srcLocation = {};
        srcLocation.transfer_buffer = transferBuffer;
        srcLocation.offset = 0;

        SDL_GPUBufferRegion dstRegion = {};
        dstRegion.buffer = m_buffer;
        dstRegion.offset = 0;
        dstRegion.size = sizeof(vertices);

        SDL_UploadToGPUBuffer(copyPass, &srcLocation, &dstRegion, false);

        SDL_EndGPUCopyPass(copyPass);
        SDL_SubmitGPUCommandBuffer(uploadCmd);
        SDL_WaitForGPUIdle(m_device);

        SDL_ReleaseGPUTransferBuffer(m_device, transferBuffer);

        return true;
      }

      /**
       * @brief Return the GPU vertex buffer handle.
       */
      SDL_GPUBuffer *getBuffer() const {
        return m_buffer;
      }

      /**
       * @brief Return an SDL_GPUBufferBinding for this buffer at offset 0.
       *
       * Convenient for passing directly to SDL_BindGPUVertexBuffers().
       */
      SDL_GPUBufferBinding getBinding() const {
        SDL_GPUBufferBinding binding = {};
        binding.buffer = m_buffer;
        binding.offset = 0;
        return binding;
      }

      virtual ~QuadVertexBuffer() {
        cleanup();
      }

      /**
       * @brief Release the GPU vertex buffer.
       *
       * Safe to call multiple times.
       */
      void cleanup() {
        if (m_buffer) {
          spdlog::info("Releasing QuadVertexBuffer");
          GPU_RELEASE_BUFFER(m_device, m_buffer);
          spdlog::info("QuadVertexBuffer released");
          m_buffer = nullptr;
          spdlog::info("QuadVertexBuffer pointer set to nullptr");
          m_device = nullptr;
          spdlog::info("QuadVertexBuffer device pointer set to nullptr");
        }
      }

    private:
      QuadVertexBuffer() = default;
      QuadVertexBuffer(const QuadVertexBuffer &) = delete;
      QuadVertexBuffer &operator=(const QuadVertexBuffer &) = delete;

      SDL_GPUDevice *m_device = nullptr;
      SDL_GPUBuffer *m_buffer = nullptr;
  };
}