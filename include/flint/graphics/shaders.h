// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once
#include "flint/core/config.h"
#include "flint/core/log.h"
#include "flint/graphics/gpu/gpu-tracker.h"

#include <SDL3/SDL_gpu.h>

#include <memory>

namespace Flint {
  /**
   * @brief Identifies which stage of the GPU pipeline a shader targets.
   */
  enum class ShaderStage {
    Vertex,  /**< Vertex processing stage. */
    Fragment /**< Fragment/pixel processing stage. */
  };

  /**
   * @brief Identifies the binary format of compiled shader bytecode.
   */
  enum class ShaderFormat {
    SPIRV, /**< Vulkan SPIR-V (used on Linux/Windows). */
    MSL,   /**< Apple Metal Shading Language (used on macOS/iOS). */
    DXIL   /**< DirectX Intermediate Language (used on Windows D3D12). */
  };

  /**
   * @brief Map the configured graphics backend to the compiled shader format it expects.
   *
   * METAL -> MSL, D3D12 -> DXIL, and all other values fall back to SPIR-V so Vulkan and AUTO
   * share the same binaries. Unknown backends also safely default to SPIR-V.
   *
   * @param backend Graphics backend selected at runtime.
   * @return ShaderFormat matching the backend's bytecode requirements.
   */
  inline ShaderFormat getShaderFormat(GRAPHICS_BACKEND backend) {
    switch (backend) {
      case GRAPHICS_BACKEND::METAL:
        {
          return ShaderFormat::MSL;
        }
      case GRAPHICS_BACKEND::D3D12:
        {
          return ShaderFormat::DXIL;
        }
      case GRAPHICS_BACKEND::VULKAN:
      case GRAPHICS_BACKEND::AUTO:
      default:
        {
          return ShaderFormat::SPIRV;
        }
    }
  }

  /**
   * @brief Return the file extension corresponding to a given ShaderFormat.
   *
   * Mirrors the mapping performed by getShaderFormat() so filesystem lookups match runtime
   * expectations. Defaults to ".spv" to provide a Vulkan-compatible fallback.
   *
   * @return ".spv", ".msl", or ".dxil" depending on the format; ".spv" if unrecognized.
   */
  inline const char *getShaderExtension(ShaderFormat format) {
    if (format == ShaderFormat::SPIRV) {
      return ".spv";
    }
    if (format == ShaderFormat::MSL) {
      return ".msl";
    }
    if (format == ShaderFormat::DXIL) {
      return ".dxil";
    }
    return ".spv";
  }

  /**
   * @brief Owns a pair of SDL GPU shaders (vertex + fragment) tied to one SDL_GPUDevice.
   *
   * Shaders are loaded from precompiled bytecode via loadFromMemory() and stay alive until
   * cleanup() or destruction, guaranteeing GPU resources are reclaimed even if only one stage
   * was created.
   */
  class Shader {
    public:
      /**
       * @brief Construct a Shader bound to @p device and configured for @p format binaries.
       *
       * @param device SDL GPU device that will own the shader objects.
       * @param format Shader bytecode format used to set entry points and SDL formats.
       */
      Shader(SDL_GPUDevice *device, ShaderFormat format)
        : m_device(device),
          m_format(format) {
      }

      virtual ~Shader() {
        FLINT_ENGINE_INFO("Shader class destroyed");
        cleanup();
      }

      /**
       * @brief Compile and upload a shader stage from bytecode already present in memory.
       *
       * The supplied data must remain valid for the duration of the call. Reloading a stage
       * replaces any existing SDL shader of the same type after releasing it.
       *
       * @param stage              Which stage to load (Vertex or Fragment).
       * @param data               Pointer to shader bytecode.
       * @param size               Size of @p data in bytes.
       * @param numSamplers        Number of texture samplers declared in the shader.
       * @param numStorageTextures Number of storage textures declared in the shader.
       * @param numStorageBuffers  Number of storage buffers declared in the shader.
       * @param numUniformBuffers  Number of uniform buffers declared in the shader.
       * @return true if creation succeeded; false if SDL reports an error.
       */
      bool loadFromMemory(ShaderStage stage, const void *data, size_t size, Uint32 numSamplers = 0,
                          Uint32 numStorageTextures = 0, Uint32 numStorageBuffers = 0,
                          Uint32 numUniformBuffers = 0) {
        SDL_GPUShaderCreateInfo createInfo{};
        createInfo.code = static_cast<const Uint8 *>(data);
        createInfo.code_size = size;
        createInfo.entrypoint = (m_format == ShaderFormat::MSL) ? "main0" : "main";

        switch (m_format) {
          case ShaderFormat::SPIRV:
            createInfo.format = SDL_GPU_SHADERFORMAT_SPIRV;
            break;
          case ShaderFormat::MSL:
            createInfo.format = SDL_GPU_SHADERFORMAT_MSL;
            break;
          case ShaderFormat::DXIL:
            createInfo.format = SDL_GPU_SHADERFORMAT_DXIL;
            break;
          default:
            return false;
        }

        createInfo.stage = (stage == ShaderStage::Vertex) ? SDL_GPU_SHADERSTAGE_VERTEX
                                                          : SDL_GPU_SHADERSTAGE_FRAGMENT;

        createInfo.num_samplers = numSamplers;
        createInfo.num_storage_textures = numStorageTextures;
        createInfo.num_storage_buffers = numStorageBuffers;
        createInfo.num_uniform_buffers = numUniformBuffers;

        SDL_GPUShader *shader = SDL_CreateGPUShader(m_device, &createInfo);
        if (!shader) {
          FLINT_ENGINE_ERROR("Failed to create shader: {}", SDL_GetError());
          return false;
        }

        if (stage == ShaderStage::Vertex) {
          if (m_vertexShader) {
            GPU_RELEASE_SHADER(m_device, m_vertexShader);
          }
          m_vertexShader = shader;
          GPU_TRACK_SHADER(m_vertexShader, "Vertex Shader in Shader class");
        } else {
          if (m_fragmentShader) {
            GPU_RELEASE_SHADER(m_device, m_fragmentShader);
          }
          m_fragmentShader = shader;
          GPU_TRACK_SHADER(m_fragmentShader, "Fragment Shader in Shader class");
        }

        return true;
      }

      /** @brief Return the vertex shader handle tracked by this object (nullptr if absent). */
      SDL_GPUShader *getVertexShader() const {
        return m_vertexShader;
      }

      /** @brief Return the fragment shader handle tracked by this object (nullptr if absent). */
      SDL_GPUShader *getFragmentShader() const {
        return m_fragmentShader;
      }

      /** @brief Return the SDL GPU device that owns these shaders (may be nullptr before init). */
      SDL_GPUDevice *getDevice() const {
        return m_device;
      }

      /**
       * @brief Release both shader stages, if present, and reset their handles to nullptr.
       *
       * Safe to call multiple times and invoked automatically by the destructor.
       */
      void cleanup() {
        FLINT_ENGINE_INFO("Releasing Shader resources");
        if (m_vertexShader) {
          FLINT_ENGINE_INFO("Releasing vertex shader");
          GPU_RELEASE_SHADER(m_device, m_vertexShader);
          m_vertexShader = nullptr;
        }
        if (m_fragmentShader) {
          FLINT_ENGINE_INFO("Releasing fragment shader");
          GPU_RELEASE_SHADER(m_device, m_fragmentShader);
          m_fragmentShader = nullptr;
        }
        FLINT_ENGINE_INFO("Shader resources released");
      }

    protected:
      SDL_GPUDevice *m_device = nullptr;
      SDL_GPUShader *m_vertexShader = nullptr;
      SDL_GPUShader *m_fragmentShader = nullptr;
      ShaderFormat   m_format;
  };
}
