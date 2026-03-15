#pragma once
#include <spdlog/spdlog.h>

#include <memory>
#include <vector>

#include <SDL3/SDL_gpu.h>
#include <flint/graphics/gpu/gpu-tracker.h>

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
   * @brief Return the shader format appropriate for the current platform.
   *
   * @return ShaderFormat::MSL on Apple platforms, ShaderFormat::SPIRV elsewhere.
   */
  inline ShaderFormat getPlatformShaderFormat() {
#ifdef __APPLE__
    return ShaderFormat::MSL;
#else
    return ShaderFormat::SPIRV;
#endif
  }

  /**
   * @brief Return the file extension corresponding to the current platform's shader format.
   *
   * @return ".spv", ".msl", or ".dxil" depending on the platform.
   */
  inline const char *getShaderExtension() {
    if (getPlatformShaderFormat() == ShaderFormat::SPIRV) {
      return ".spv";
    }
    if (getPlatformShaderFormat() == ShaderFormat::MSL) {
      return ".msl";
    }
    if (getPlatformShaderFormat() == ShaderFormat::DXIL) {
      return ".dxil";
    }
    return ".spv";
  }

  /**
   * @brief Append the platform-specific shader extension to @p basePath.
   *
   * @param basePath Base path without extension (e.g. "shaders/sprite.vert").
   * @return Full platform-specific path (e.g. "shaders/sprite.vert.spv").
   */
  inline std::string getShaderPath(const std::string &basePath) {
    return basePath + getShaderExtension();
  }

  /**
   * @brief Owns a pair of SDL GPU shaders (vertex + fragment) for one rendering pipeline.
   *
   * Shaders are loaded from in-memory bytecode via loadFromMemory().  The
   * Shader object keeps both stages alive until cleanup() or destruction.
   */
  class Shader {
    public:
      /**
       * @brief Construct a Shader bound to @p device.
       *
       * @param device SDL GPU device that will own the shader objects.
       */
      Shader(SDL_GPUDevice *device)
        : m_device(device) {
      }

      virtual ~Shader() {
        spdlog::info("Shader class destroyed");
        cleanup();
      }

      /**
       * @brief Compile and upload a shader stage from bytecode in memory.
       *
       * @param stage              Which stage to load (Vertex or Fragment).
       * @param data               Pointer to shader bytecode.
       * @param size               Size of @p data in bytes.
       * @param format             Bytecode format (SPIRV, MSL, or DXIL).
       * @param numSamplers        Number of texture samplers declared in the shader.
       * @param numStorageTextures Number of storage textures declared in the shader.
       * @param numStorageBuffers  Number of storage buffers declared in the shader.
       * @param numUniformBuffers  Number of uniform buffers declared in the shader.
       * @return true if the shader stage was created successfully.
       */
      bool loadFromMemory(ShaderStage stage, const void *data, size_t size, ShaderFormat format,
                          Uint32 numSamplers = 0, Uint32 numStorageTextures = 0,
                          Uint32 numStorageBuffers = 0, Uint32 numUniformBuffers = 0) {
        SDL_GPUShaderCreateInfo createInfo{};
        createInfo.code = static_cast<const Uint8 *>(data);
        createInfo.code_size = size;
        createInfo.entrypoint = (format == ShaderFormat::MSL) ? "main0" : "main";

        switch (format) {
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
          spdlog::error("Failed to create shader: {}", SDL_GetError());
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

      /** @brief Return the vertex shader handle, or nullptr if not yet loaded. */
      SDL_GPUShader *getVertexShader() const {
        return m_vertexShader;
      }

      /** @brief Return the fragment shader handle, or nullptr if not yet loaded. */
      SDL_GPUShader *getFragmentShader() const {
        return m_fragmentShader;
      }

      /** @brief Return the SDL GPU device that owns these shaders. */
      SDL_GPUDevice *getDevice() const {
        return m_device;
      }

      /**
       * @brief Release both shader stages and reset their handles to nullptr.
       *
       * Safe to call multiple times.
       */
      void cleanup() {
        spdlog::info("Releasing Shader resources");
        if (m_vertexShader) {
          spdlog::info("Releasing vertex shader");
          GPU_RELEASE_SHADER(m_device, m_vertexShader);
          m_vertexShader = nullptr;
        }
        if (m_fragmentShader) {
          spdlog::info("Releasing fragment shader");
          GPU_RELEASE_SHADER(m_device, m_fragmentShader);
          m_fragmentShader = nullptr;
        }
        spdlog::info("Shader resources released");
      }

    protected:
      SDL_GPUDevice *m_device = nullptr;
      SDL_GPUShader *m_vertexShader = nullptr;
      SDL_GPUShader *m_fragmentShader = nullptr;
  };
}