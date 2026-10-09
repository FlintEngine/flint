// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/core/game-module-loader.h"

#include "flint/core/log.h"

#include <chrono>
#include <filesystem>
#include <optional>
#include <system_error>
#include <utility>

#ifdef _WIN32
  #include <process.h>
#else
  #include <unistd.h>
#endif

namespace Flint {

  GameModuleLoader::GameModuleLoader(std::filesystem::path modulePath)
    : m_modulePath(std::move(modulePath)) {
  }

  GameModuleLoader::~GameModuleLoader() {
    unload();
  }

  bool GameModuleLoader::load() {
    if (m_library.isLoaded()) {
      return true;
    }

    std::error_code error;
    const auto      writeTime = std::filesystem::last_write_time(m_modulePath, error);

    if (error) {
      FLINT_ENGINE_ERROR("Failed to inspect game module '{}': {}", m_modulePath.string(),
                         error.message());
      return false;
    }

    return loadGeneration(writeTime);
  }

  bool GameModuleLoader::prepareReload() {
    if (!m_pendingWriteTime || m_pendingShadowPath.empty()) {
      return false;
    }

    if (m_pendingLibrary.isLoaded()) {
      return true;
    }

    m_nextPrepareAttempt = std::chrono::steady_clock::now() + std::chrono::milliseconds(100);

    std::error_code error;

    std::filesystem::copy_file(m_modulePath, m_pendingShadowPath,
                               std::filesystem::copy_options::overwrite_existing, error);

    if (error) {
      if (!m_prepareFailureLogged) {
        FLINT_ENGINE_WARN("Code hot reload: game module is temporarily "
                          "unavailable, retrying: {}",
                          error.message());

        m_prepareFailureLogged = true;
      }

      return false;
    }

    DynamicLibrary pendingLibrary;

    if (!pendingLibrary.tryLoad(m_pendingShadowPath)) {
      if (!m_prepareFailureLogged) {
        FLINT_ENGINE_WARN("Code hot reload: pending game module could "
                          "not be loaded, retrying");

        m_prepareFailureLogged = true;
      }

      std::filesystem::remove(m_pendingShadowPath, error);

      return false;
    }

    m_pendingLibrary = std::move(pendingLibrary);
    m_pendingLibraryWriteTime = *m_pendingWriteTime;

    m_prepareFailureLogged = false;

    return true;
  }

  void GameModuleLoader::commitReload() {
    if (!m_pendingLibrary.isLoaded()) {
      return;
    }

    if (m_library.isLoaded()) {
      m_retiredGenerations.push_back({
          .library = std::move(m_library),
          .shadowPath = std::move(m_shadowPath),
      });
    }

    m_library = std::move(m_pendingLibrary);
    m_shadowPath = std::move(m_pendingShadowPath);

    m_lastWriteTime = m_pendingLibraryWriteTime;

    m_pendingShadowPath.clear();

    m_pendingWriteTime.reset();
    m_pendingLibraryWriteTime = {};
    m_nextPrepareAttempt = {};

    m_prepareFailureLogged = false;
  }

  void GameModuleLoader::rejectReload() {
    if (m_pendingWriteTime) {
      m_lastWriteTime = *m_pendingWriteTime;
    }

    clearPendingReload();
  }

  MODULE_UPDATE_RESULT GameModuleLoader::update() {
    std::error_code error;

    const auto writeTime = std::filesystem::last_write_time(m_modulePath, error);

    if (error) {
      if (!m_inspectionFailureLogged) {
        FLINT_ENGINE_WARN("Code hot reload: game module temporarily unavailable: {}",
                          error.message());

        m_inspectionFailureLogged = true;
      }

      return MODULE_UPDATE_RESULT::NoChange;
    }

    m_inspectionFailureLogged = false;

    if (writeTime == m_lastWriteTime) {
      if (m_pendingWriteTime) {
        clearPendingReload();
      }

      return MODULE_UPDATE_RESULT::NoChange;
    }

    if (!m_pendingWriteTime || *m_pendingWriteTime != writeTime) {
      beginPendingReload(writeTime);

      return MODULE_UPDATE_RESULT::NoChange;
    }

    const auto now = std::chrono::steady_clock::now();

    if (now < m_nextPrepareAttempt) {
      return MODULE_UPDATE_RESULT::NoChange;
    }

    return MODULE_UPDATE_RESULT::ReloadRequired;
  }

  void GameModuleLoader::unload() {
    clearPendingReload();

    std::error_code error;

    m_library.unload();

    if (!m_shadowPath.empty()) {
      std::filesystem::remove(m_shadowPath, error);

      m_shadowPath.clear();
    }

    for (auto &generation : m_retiredGenerations) {
      generation.library.unload();

      if (!generation.shadowPath.empty()) {
        std::filesystem::remove(generation.shadowPath, error);
      }
    }

    m_inspectionFailureLogged = false;
    m_retiredGenerations.clear();
  }

  bool GameModuleLoader::loadGeneration(std::filesystem::file_time_type writeTime) {
    const auto shadowPath = createShadowPath();

    std::error_code error;

    std::filesystem::copy_file(m_modulePath, shadowPath,
                               std::filesystem::copy_options::overwrite_existing, error);

    if (error) {
      FLINT_ENGINE_ERROR("Failed to copy game module '{}' to '{}': {}", m_modulePath.string(),
                         shadowPath.string(), error.message());

      std::error_code removeError;
      std::filesystem::remove(shadowPath, removeError);

      return false;
    }

    DynamicLibrary newLibrary;

    if (!newLibrary.load(shadowPath)) {
      FLINT_ENGINE_ERROR("Failed to load game module generation '{}'", shadowPath.string());

      std::filesystem::remove(shadowPath, error);
      return false;
    }

    m_library = std::move(newLibrary);
    m_shadowPath = shadowPath;
    m_lastWriteTime = writeTime;

    FLINT_ENGINE_DEBUG("Loaded game module generation '{}'", shadowPath.string());

    return true;
  }

  void GameModuleLoader::beginPendingReload(std::filesystem::file_time_type writeTime) {
    clearPendingReload();

    const auto now = std::chrono::steady_clock::now();

    m_pendingWriteTime = writeTime;
    m_nextPrepareAttempt = now + std::chrono::milliseconds(150);

    m_pendingShadowPath = createShadowPath();

    m_prepareFailureLogged = false;
  }

  void GameModuleLoader::clearPendingReload() {
    m_pendingLibrary.unload();

    std::error_code error;

    if (!m_pendingShadowPath.empty()) {
      std::filesystem::remove(m_pendingShadowPath, error);
    }

    m_pendingShadowPath.clear();

    m_pendingWriteTime.reset();
    m_pendingLibraryWriteTime = {};

    m_nextPrepareAttempt = {};

    m_prepareFailureLogged = false;
  }

  std::uint64_t GameModuleLoader::getProcessId() {
#ifdef _WIN32
    return static_cast<std::uint64_t>(_getpid());
#else
    return static_cast<std::uint64_t>(getpid());
#endif
  }

  std::filesystem::path GameModuleLoader::createShadowPath() {
    ++m_generation;

    const auto filename = m_modulePath.stem().string() + "_" + std::to_string(getProcessId()) +
                          "_" + std::to_string(m_generation) + m_modulePath.extension().string();

    return m_modulePath.parent_path() / filename;
  }

}
