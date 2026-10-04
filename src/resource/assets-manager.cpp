// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/resource/assets-manager.h"

#include "flint/core/log.h"

#include <SDL3/SDL.h>

#include <stdexcept>
#include <utility>
#include <vector>

namespace Flint {
  GPUTexture &AssetManager::getTexture(const std::string &path) {
    auto it = m_textures.find(path);

    if (it != m_textures.end()) {
      return it->second.texture;
    }

    const uint64_t revision = m_loader.getAssetRevision(path);
    auto           data = m_loader.getAsset(path);

    GPUTexture texture;

    if (!texture.loadFromMemory(m_gpuDevice, data.data(), data.size())) {
      throw std::runtime_error("Failed to load texture: " + path);
    }

    auto result = m_textures.emplace(path, CachedTexture{std::move(texture), revision});

    return result.first->second.texture;
  }

  void AssetManager::update() {
    if (!m_hotReloadEnabled) {
      return;
    }

    if (m_hotReloadClock.getElapsedMilliseconds() < HOT_RELOAD_INTERVAL) {
      return;
    }

    m_hotReloadClock.restart();

    for (auto &[path, cached] : m_textures) {
      const uint64_t revision = m_loader.getAssetRevision(path);
      if (revision == 0) {
        if (!cached.missing) {
          FLINT_ENGINE_WARN("Asset missing, keeping cached copy: {}", path);
          cached.missing = true;
        }
        continue;
      }
      if (cached.missing) {
        FLINT_ENGINE_INFO("Asset returned: {}", path);
        cached.missing = false;
      }
      if (revision == cached.revision) {
        continue;
      }

      try {
        auto data = m_loader.getAsset(path);

        GPUTexture texture;

        // Hot-reload: failed reload keeps the last-good texture instead of crashing.
        if (texture.loadFromMemory(m_gpuDevice, data.data(), data.size())) {
          cached.texture = std::move(texture);
          cached.revision = revision;
          FLINT_ENGINE_DEBUG("Reloaded texture: {}", path);
        } else {
          cached.revision = revision;
          FLINT_ENGINE_WARN("Reload failed to decode, keeping old texture: {}", path);
        }
      } catch (const std::exception &e) {
        cached.revision = revision;
        FLINT_ENGINE_WARN("Reload could not read '{}' ({}), keeping old texture", path, e.what());
      }
    }

    std::vector<uint64_t> toFire;

    for (auto &[id, watchedAsset] : m_watched) {
      const uint64_t revision = m_loader.getAssetRevision(watchedAsset.path);
      if (revision == 0) {
        if (!watchedAsset.missing) {
          FLINT_ENGINE_WARN("Watched asset missing: {}", watchedAsset.path);
          watchedAsset.missing = true;
        }
        watchedAsset.pendingRevision = 0;
        watchedAsset.pendingSince = 0;
        continue;
      }
      if (watchedAsset.missing) {
        FLINT_ENGINE_INFO("Watched asset returned: {}", watchedAsset.path);
        watchedAsset.missing = false;
      }
      if (revision == watchedAsset.revision) {
        watchedAsset.pendingRevision = 0;
        watchedAsset.pendingSince = 0;
        continue;
      }

      if (revision != watchedAsset.pendingRevision) {
        FLINT_ENGINE_INFO("Watched asset changed: {}", watchedAsset.path);
        watchedAsset.pendingRevision = revision;
        watchedAsset.pendingSince = SDL_GetTicks();
        continue;
      }

      if (SDL_GetTicks() - watchedAsset.pendingSince < PENDING_RELOAD_INTERVAL) {
        continue;
      }

      watchedAsset.revision = revision;
      if (watchedAsset.callback) {
        toFire.push_back(id);
      }
    }

    for (const uint64_t watchId : toFire) {
      auto it = m_watched.find(watchId);
      if (it == m_watched.end()) {
        continue;
      }

      ReloadCallback    callback = it->second.callback;
      const std::string path = it->second.path;

      try {
        callback(path);
      } catch (const std::exception &e) {
        FLINT_ENGINE_WARN("Reload callback for '{}' failed ({}). Waiting for the next file change.",
                          path, e.what());
      } catch (...) {
        FLINT_ENGINE_WARN("Reload callback for '{}' failed (unknown exception). "
                          "Waiting for the next file change.",
                          path);
      }
    }
  }

  AssetManager::WatchHandle AssetManager::watch(const std::string &path, ReloadCallback callback) {
    const uint64_t id = m_nextWatchId++;
    m_watched.emplace(id, WatchedAsset{
                              .path = path,
                              .revision = m_loader.getAssetRevision(path),
                              .callback = std::move(callback),
                          });
    return WatchHandle{this, id, m_managerLifetime};
  }

  void AssetManager::unwatch(uint64_t id) {
    m_watched.erase(id);
  }
}
