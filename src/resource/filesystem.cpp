// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/resource/filesystem.h"

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

namespace Flint {

  std::vector<char> FileSystem::getAsset(const std::string &path) {
    const auto assetPath = resolvePath(path);

    std::ifstream file(assetPath, std::ios::binary | std::ios::ate);

    if (!file) {
      throw std::runtime_error("Failed to open asset: " + assetPath.string());
    }

    const auto size = file.tellg();
    if (size < 0) {
      throw std::runtime_error("Failed to get size of asset: " + assetPath.string());
    }
    file.seekg(0, std::ios::beg);

    std::vector<char> data(static_cast<std::size_t>(size));

    if (size > 0 && !file.read(data.data(), static_cast<std::streamsize>(size))) {
      throw std::runtime_error("Failed to read asset: " + assetPath.string());
    }

    return data;
  }

  uint64_t FileSystem::getAssetRevision(const std::string &path) const {
    const auto assetPath = tryResolvePath(path);
    if (!assetPath) {
      return 0;
    }

    std::error_code errCode;
    if (!std::filesystem::is_regular_file(*assetPath, errCode) || errCode) {
      return 0;
    }

    const auto time = std::filesystem::last_write_time(*assetPath, errCode);
    if (errCode) {
      return 0;
    }
    const auto revision = static_cast<uint64_t>(time.time_since_epoch().count());
    return revision == 0 ? 1 : revision;
  }

  bool FileSystem::hasAsset(const std::string &path) const {
    const auto assetPath = tryResolvePath(path);
    if (!assetPath) {
      return false;
    }

    std::error_code errCode;
    return std::filesystem::is_regular_file(*assetPath, errCode) && !errCode;
  }

  std::optional<std::filesystem::path> FileSystem::tryResolvePath(const std::string &path) const {
    const std::filesystem::path relPath(path);
    if (!relPath.root_name().empty() || !relPath.root_directory().empty()) {
      return std::nullopt;
    }

    std::error_code errCode;
    const auto      rootCanon = std::filesystem::weakly_canonical(m_root, errCode);
    if (errCode) {
      return std::nullopt;
    }

    const auto candidate = std::filesystem::weakly_canonical(m_root / relPath, errCode);
    if (errCode) {
      return std::nullopt;
    }

    const auto rel = candidate.lexically_relative(rootCanon);
    if (rel.empty() || *rel.begin() == "..") {
      return std::nullopt;
    }
    return candidate;
  }

  std::filesystem::path FileSystem::resolvePath(const std::string &path) const {
    auto resolved = tryResolvePath(path);
    if (!resolved) {
      throw std::runtime_error("Invalid asset path: " + path);
    }
    return *resolved;
  }
}
