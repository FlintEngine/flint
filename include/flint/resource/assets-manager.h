// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/core/api.h"
#include "flint/core/asset-loader.h"
#include "flint/graphics/gpu/gpu-texture.h"
#include "flint/time/time.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>

namespace Flint {

  /**
   * @brief Central resource cache and hot-reload coordinator.
   *
   * AssetManager sits between game code and the raw byte-loading layer
   * (@ref IAssetLoader).  It caches GPU textures so repeated calls to
   * getTexture() never re-upload the same asset, and—when hot-reload is
   * enabled—polls the loader for revision bumps every @ref HOT_RELOAD_INTERVAL
   * milliseconds, invoking registered callbacks so the game can react without
   * restarting.
   *
   * Ownership and lifetime
   * ----------------------
   * AssetManager is non-copyable.  Callbacks registered via watch() are
   * automatically cancelled when their @ref WatchHandle is destroyed, which
   * prevents use-after-free if a system outlives the manager.
   *
   * @note SDL_GPUDevice must outlive this object; the manager does not take
   *       ownership of the device pointer.
   */
  class AssetManager {
      struct ManagerLifetime {};

      AssetManager(const AssetManager &) = delete;
      AssetManager &operator=(const AssetManager &) = delete;

    public:
      /**
       * @brief Construct an AssetManager.
       *
       * @param loader         Byte-level asset loader used for all reads and
       *                       revision queries.
       * @param gpuDevice      SDL GPU device used to upload textures.
       * @param hotReloadEnable Whether to poll for asset changes in update().
       */
      AssetManager(IAssetLoader &loader, SDL_GPUDevice *gpuDevice, bool hotReloadEnable)
        : m_loader(loader),
          m_gpuDevice(gpuDevice),
          m_hotReloadEnabled(hotReloadEnable) {
        m_hotReloadClock.start();
      }

      /**
       * @brief Destroy the AssetManager.
       *
       * Releases the shared lifetime token so that all outstanding @ref
       * WatchHandle objects become inactive immediately, preventing any
       * post-destruction unwatch() calls.
       */
      ~AssetManager() {
        m_managerLifetime.reset();
      }

      /**
       * @brief Callback type invoked when a watched asset is reloaded.
       *
       * The argument is the asset path that changed.
       */
      using ReloadCallback = std::function<void(const std::string &)>;

      /**
       * @brief RAII handle returned by watch().
       *
       * While a WatchHandle is alive the associated callback remains registered.
       * Destroying or resetting the handle automatically deregisters it.
       * Handles are move-only; they cannot be copied.
       *
       * Example
       * -------
       * @code
       * // Callback fires whenever "textures/hero.png" is reloaded.
       * auto handle = assets.watch("textures/hero.png", [&](const std::string &path) {
       *     reloadHeroSprite();
       * });
       * // handle goes out of scope → watch is cancelled automatically.
       * @endcode
       */
      class WatchHandle {
        public:
          /** @brief Construct an empty (inactive) handle. */
          WatchHandle() = default;

          /**
           * @brief Construct an active handle tied to a specific watch entry.
           *
           * @param manager         Owning AssetManager.
           * @param id              Unique watch identifier.
           * @param managerLifetime Weak pointer to the manager's lifetime token.
           */
          WatchHandle(AssetManager *manager, uint64_t id,
                      std::weak_ptr<ManagerLifetime> managerLifetime)
            : m_manager(manager),
              m_id(id),
              m_managerLifetime(std::move(managerLifetime)) {
          }

          /** @brief Destructor; calls reset() to cancel the watch if still active. */
          ~WatchHandle() {
            reset();
          }

          /** @brief Move constructor; transfers ownership and nulls the source. */
          WatchHandle(WatchHandle &&other) noexcept
            : m_manager(other.m_manager),
              m_id(other.m_id),
              m_managerLifetime(std::move(other.m_managerLifetime)) {
            other.m_manager = nullptr;
          }

          /**
           * @brief Move-assignment operator.
           *
           * Cancels any existing watch on @c *this before taking ownership
           * from @p other.
           */
          WatchHandle &operator=(WatchHandle &&other) noexcept {
            if (this != &other) {
              reset();

              m_manager = other.m_manager;
              m_id = other.m_id;
              m_managerLifetime = std::move(other.m_managerLifetime);

              other.m_manager = nullptr;
            }
            return *this;
          }

          WatchHandle(const WatchHandle &) = delete;
          WatchHandle &operator=(const WatchHandle &) = delete;

          /**
           * @brief Return whether this handle is still registered.
           *
           * Returns @c false once reset() has been called or the owning
           * AssetManager has been destroyed.
           *
           * @return @c true if the watch is active.
           */
          [[nodiscard]] bool isActive() const {
            return m_manager != nullptr && !m_managerLifetime.expired();
          }

          /**
           * @brief Cancel the watch and release the handle.
           *
           * Safe to call more than once; subsequent calls are no-ops.
           */
          void reset() {
            if (m_manager && !m_managerLifetime.expired()) {
              m_manager->unwatch(m_id);
            }

            m_manager = nullptr;
            m_managerLifetime.reset();
          }

        private:
          AssetManager *m_manager = nullptr;
          uint64_t      m_id = 0;

          std::weak_ptr<ManagerLifetime> m_managerLifetime;
      };

      /**
       * @brief Return a GPU texture for @p path, uploading it on first access.
       *
       * Subsequent calls with the same path return the cached texture without
       * re-uploading.
       *
       * @warning The referenced texture is reassigned in place when hot-reload
       *          replaces the asset, so a reference held across frames may point
       *          at different GPU resources than when it was obtained. Re-call
       *          getTexture() each frame rather than caching the reference.
       *
       * @param path Asset path relative to the loader's root.
       * @return Reference to the cached @ref GPUTexture.
       * @throws std::runtime_error if the asset cannot be retrieved or uploaded.
       */
      FLINT_API GPUTexture &getTexture(const std::string &path);

      /**
       * @brief Register a callback to be invoked whenever @p path is reloaded.
       *
       * The callback fires during update() after the hot-reload interval elapses
       * and the loader reports a new revision for @p path.  The watch is
       * automatically cancelled when the returned @ref WatchHandle is destroyed.
       *
       * A change is delivered at most once per @ref HOT_RELOAD_INTERVAL and only
       * after the revision has been stable for @ref PENDING_RELOAD_INTERVAL, so
       * a callback can lag the file write by roughly 400 ms.
       *
       * Exceptions thrown from the callback are caught and logged; the change is
       * treated as delivered and will not be retried until the asset changes
       * again.  Callbacks run after the watch map has been scanned, so calling
       * watch() or destroying a @ref WatchHandle from inside one is safe.
       *
       * @param path     Asset path to monitor.
       * @param callback Function called with @p path when the asset changes.
       * @return A move-only handle whose lifetime controls the watch registration.
       */
      [[nodiscard]] FLINT_API WatchHandle watch(const std::string &path, ReloadCallback callback);

      /**
       * @brief Poll for hot-reload changes and fire pending callbacks.
       *
       * Must be called once per frame (or at any other regular interval).
       * When hot-reload is disabled, this is a no-op.  Internally, the method
       * checks elapsed time against @ref HOT_RELOAD_INTERVAL and
       * @ref PENDING_RELOAD_INTERVAL to debounce rapid file-save events.
       *
       * A texture whose reload fails to read or decode keeps its previous
       * contents and is retried on the next revision change.  An asset whose
       * revision drops to 0 is logged once as missing, and its cached copy is
       * kept until it reappears.
       */
      FLINT_API void update();

      /**
       * @brief Return a reference to the underlying asset loader.
       *
       * Useful for one-off raw asset reads that the manager does not cache.
       *
       * @return Reference to the @ref IAssetLoader provided at construction.
       */
      IAssetLoader &getLoader() {
        return m_loader;
      }

      /**
       * @brief Enable or disable hot-reload polling.
       *
       * When set to @c false, update() becomes a no-op and no callbacks are
       * fired.  Existing watch registrations are preserved and will resume
       * firing if hot-reload is re-enabled.
       *
       * @param enabled @c true to enable hot-reload, @c false to disable.
       */
      void setHotReloadEnabled(bool enabled) {
        m_hotReloadEnabled = enabled;
      }

      /**
       * @brief Return whether hot-reload polling is currently active.
       *
       * @return @c true if update() will poll for asset changes.
       */
      [[nodiscard]] bool isHotReloadEnabled() const {
        return m_hotReloadEnabled;
      }

    private:
      std::shared_ptr<ManagerLifetime> m_managerLifetime = std::make_shared<ManagerLifetime>();

      /** @brief Remove the watch entry with the given @p id. */
      FLINT_API void unwatch(uint64_t id);

      /** @brief Per-path texture cache entry. */
      struct CachedTexture {
          GPUTexture texture;
          uint64_t   revision = 0;
          bool       missing = false;
      };

      /** @brief State tracked for each registered asset watch. */
      struct WatchedAsset {
          std::string    path;
          uint64_t       revision = 0;
          uint64_t       pendingRevision = 0;  ///< Revision seen but not yet delivered.
          uint64_t       pendingSince = 0;     ///< Timestamp when the pending change was detected.
          ReloadCallback callback;
          bool           missing = false;
      };

      IAssetLoader  &m_loader;
      SDL_GPUDevice *m_gpuDevice = nullptr;

      bool  m_hotReloadEnabled = false;
      Clock m_hotReloadClock;
      /** @brief Milliseconds between loader revision polls. */
      static constexpr uint64_t HOT_RELOAD_INTERVAL = 250;
      /** @brief Milliseconds to wait after a change before firing the callback (debounce). */
      static constexpr uint64_t PENDING_RELOAD_INTERVAL = 150;

      std::unordered_map<std::string, CachedTexture> m_textures;
      std::unordered_map<uint64_t, WatchedAsset>     m_watched;
      uint64_t                                       m_nextWatchId = 1;
  };
}
