// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once
#include "flint/core/log.h"
#include "flint/platform/process.h"

#include <filesystem>
#include <string>
#include <vector>

namespace Flint {

  /**
   * @brief Selects which GPU backend Flint should initialize.
   *
   * AUTO defers to resolveBackend() to pick a platform-appropriate default; other values force
   * Vulkan, Metal, or D3D12 explicitly.
   */
  enum class GRAPHICS_BACKEND {
    AUTO,   /**< Let Flint choose a backend appropriate for the platform. */
    VULKAN, /**< Force the Vulkan renderer. */
    METAL,  /**< Force the Metal renderer (Apple platforms). */
    D3D12   /**< Force the Direct3D 12 renderer. */
  };

  enum class GRAPHICS_PRESENT_MODE {
    IMMEDIATE,
    VSYNC,
    MAILBOX
  };

  /**
   * @brief Convert AUTO into a concrete backend by inspecting the target platform.
   *
   * Non-AUTO inputs are returned unchanged so call sites can safely pass user preferences through.
   */
  inline GRAPHICS_BACKEND resolveBackend(GRAPHICS_BACKEND backend) {
    if (backend != GRAPHICS_BACKEND::AUTO) {
      return backend;
    }

#if defined(__APPLE__)
    return GRAPHICS_BACKEND::METAL;
#elif defined(_WIN32) || defined(__linux__)
    return GRAPHICS_BACKEND::VULKAN;
#else
    return GRAPHICS_BACKEND::VULKAN;
#endif
  }

  /**
   * @brief Translate a backend setting into SDL's GPU driver hint string.
   *
   * Returns nullptr when letting SDL choose the driver (AUTO) or if an unknown backend slips
   * through.
   */
  inline const char *getGpuDriverHint(GRAPHICS_BACKEND backend) {
    switch (backend) {
      case GRAPHICS_BACKEND::VULKAN:
        {
          return "VULKAN";
        }
      case GRAPHICS_BACKEND::METAL:
        {
          return "METAL";
        }
      case GRAPHICS_BACKEND::D3D12:
        {
          return "direct3d12";
        }
      case GRAPHICS_BACKEND::AUTO:
      default:
        {
          return nullptr;
        }
    }
  }

  /**
   * @brief User-facing metadata and window defaults for a Flint-powered application.
   */
  struct ApplicationConfig {
      std::string appName =
          "Flint App"; /**< Application name used in logs and game module filename resolution. */
      std::string appVersion = "0.1.0"; /**< Semantic version exposed to the OS. */
      std::string appIdentifier = "com.example.flint-app"; /**< Bundle/app identifier string. */

      std::string windowTitle = "Flint"; /**< Title-bar text for the main window. */
      int         width = 1280;          /**< Default window width in pixels. */
      int         height = 720;          /**< Default window height in pixels. */

      bool resizable = true;   /**< Allow users to resize the window. */
      bool fullscreen = false; /**< Start the window in fullscreen mode. */

      std::filesystem::path assetRoot = "assets"; /**< Default root directory path. */
  };

  /**
   * @brief Engine initialization toggles that control runtime systems and GPU behavior.
   */
  struct EngineConfig {
      GRAPHICS_BACKEND      backend = GRAPHICS_BACKEND::AUTO; /**< Target GPU backend. */
      GRAPHICS_PRESENT_MODE presentMode =
          GRAPHICS_PRESENT_MODE::VSYNC; /**< Presentation swap mode (VSYNC, IMMEDIATE, or
                                           MAILBOX).*/
      float maxFPS = 0;                 /**< Maximum frames per second. <= 0 disables the limit. */

      bool enableAudio = true;        /**< Initialize the audio subsystem. */
      bool enableGamepads = true;     /**< Enable controller input support. */
      bool enableHaptics = true;      /**< Enable SDL haptics if hardware exists. */
      bool verboseSdlLogging = false; /**< Forward detailed SDL logs to stdout. */
      bool initTrueTypeFont = true;   /**< Initialize SDL_ttf for font rendering. */
      bool embedDefaultFont = true;   /**< Load embedded default font */

#ifdef NDEBUG
      bool enableAssetHotReload = false;
#else
      bool enableAssetHotReload = true;
#endif
  };

  struct LoggingConfig {
#ifdef NDEBUG
      LOG_LEVEL engineLevel = LOG_LEVEL::Warn;
      LOG_LEVEL applicationLevel = LOG_LEVEL::Info;
#else
      LOG_LEVEL engineLevel = LOG_LEVEL::Debug;
      LOG_LEVEL applicationLevel = LOG_LEVEL::Debug;
#endif
  };

  /**
   * @struct CodeHotReloadConfig
   * @brief Configuration for game module hot reloading.
   *
   * Supports reloading externally rebuilt game modules and automatically
   * triggering builds when watched source files change.
   *
   * Automatic builds require at least one watch directory and a valid
   * build command.
   *
   * Relative watch and exclusion paths are resolved against the build
   * command's working directory.
   *
   * @note Requires the engine to be compiled with
   * FLINT_ENABLE_CODE_HOT_RELOAD.
   *
   * @see ProcessCommand
   * @see GameModuleLoader
   */
  struct CodeHotReloadConfig {
      bool enabled = false; /**< Enable game module hot reloading. */

      std::vector<std::filesystem::path> watchDirectories;
      /**< Directories recursively monitored for source file changes. */

      std::vector<std::filesystem::path> excludePaths;
      /**< Files and directories excluded from source monitoring. */

      ProcessCommand buildCommand;
      /**< Command used to rebuild the game module when source files change. */
  };

  /**
   * @brief Aggregate configuration passed to the engine bootstrap code.
   */
  struct FlintConfig {
      ApplicationConfig   app{};    /**< Application-level metadata/window defaults. */
      EngineConfig        engine{}; /**< Engine runtime toggles and backend selection. */
      LoggingConfig       logging{};
      CodeHotReloadConfig codeHotReload{}; /**< Game module hot reload configuration. */
  };
}
