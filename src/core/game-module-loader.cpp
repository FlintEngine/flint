// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/core/game-module-loader.h"

#include <filesystem>
#include <system_error>
#include <utility>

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
      return false;
    }

    return loadGeneration(writeTime);
  }

  bool GameModuleLoader::prepareReload() {
    if (!m_pendingWriteTime) {
      return false;
    }

    const auto writeTime = *m_pendingWriteTime;
    const auto shadowPath = createShadowPath();

    std::error_code error;

    std::filesystem::copy_file(m_modulePath, shadowPath,
                               std::filesystem::copy_options::overwrite_existing, error);

    if (error) {
      return false;
    }

    DynamicLibrary pendingLibrary;

    if (!pendingLibrary.load(shadowPath)) {
      std::filesystem::remove(shadowPath, error);
      return false;
    }

    m_pendingLibrary = std::move(pendingLibrary);
    m_pendingShadowPath = shadowPath;
    m_pendingLibraryWriteTime = writeTime;

    return true;
  }

  void GameModuleLoader::commitReload() {
    if (!m_pendingLibrary.isLoaded()) {
      return;
    }

    const auto oldShadowPath = m_shadowPath;

    m_library = std::move(m_pendingLibrary);

    m_shadowPath = std::move(m_pendingShadowPath);
    m_lastWriteTime = m_pendingLibraryWriteTime;

    m_pendingWriteTime.reset();

    if (!oldShadowPath.empty()) {
      std::error_code error;
      std::filesystem::remove(oldShadowPath, error);
    }
  }

  void GameModuleLoader::rejectReload() {
    m_pendingLibrary.unload();

    std::error_code error;

    if (!m_pendingShadowPath.empty()) {
      std::filesystem::remove(m_pendingShadowPath, error);
    }

    m_lastWriteTime = m_pendingLibraryWriteTime;

    m_pendingShadowPath.clear();
    m_pendingWriteTime.reset();
  }

  MODULE_UPDATE_RESULT GameModuleLoader::update() {
    std::error_code error;

    const auto writeTime = std::filesystem::last_write_time(m_modulePath, error);

    if (error) {
      return MODULE_UPDATE_RESULT::Failed;
    }

    if (writeTime == m_lastWriteTime) {
      m_pendingWriteTime.reset();
      return MODULE_UPDATE_RESULT::NoChange;
    }

    if (!m_pendingWriteTime || *m_pendingWriteTime != writeTime) {
      m_pendingWriteTime = writeTime;
      m_pendingSince = std::chrono::steady_clock::now();

      return MODULE_UPDATE_RESULT::NoChange;
    }

    constexpr auto debounceTime = std::chrono::milliseconds(150);

    if (std::chrono::steady_clock::now() - m_pendingSince < debounceTime) {
      return MODULE_UPDATE_RESULT::NoChange;
    }

    return MODULE_UPDATE_RESULT::ReloadRequired;
  }

  void GameModuleLoader::unload() {
    m_library.unload();

    if (m_shadowPath.empty()) {
      return;
    }

    std::error_code error;
    std::filesystem::remove(m_shadowPath, error);

    m_shadowPath.clear();
  }

  bool GameModuleLoader::loadGeneration(std::filesystem::file_time_type writeTime) {
    const auto shadowPath = createShadowPath();

    std::error_code error;

    std::filesystem::copy_file(m_modulePath, shadowPath,
                               std::filesystem::copy_options::overwrite_existing, error);

    if (error) {
      return false;
    }

    DynamicLibrary newLibrary;

    if (!newLibrary.load(shadowPath)) {
      std::filesystem::remove(shadowPath, error);
      return false;
    }

    const auto oldShadowPath = m_shadowPath;

    m_library = std::move(newLibrary);
    m_shadowPath = shadowPath;
    m_lastWriteTime = writeTime;

    if (!oldShadowPath.empty()) {
      std::filesystem::remove(oldShadowPath, error);
    }

    return true;
  }

  std::filesystem::path GameModuleLoader::createShadowPath() {
    ++m_generation;

    const auto filename = m_modulePath.stem().string() + "_" + std::to_string(m_generation) +
                          m_modulePath.extension().string();

    return m_modulePath.parent_path() / filename;
  }

}
