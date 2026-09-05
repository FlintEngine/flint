// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace Flint {

  /**
   * @brief Abstract interface for loading raw asset data by path.
   *
   * Implementations might load from disk, a ZIP archive, or an in-memory store.
   * The engine calls getAsset() to obtain byte blobs that are then handed to
   * texture loaders, shader compilers, and so on.
   */
  class IAssetLoader {
    public:
      virtual ~IAssetLoader() = default;
      /**
       * @brief Load the asset at @p path and return its raw bytes.
       *
       * @param path Asset path, relative to the loader's root.
       * @return A vector containing the full contents of the asset.
       * @throws Implementation-defined exception if the asset cannot be found or read.
       */
      virtual std::vector<char> getAsset(const std::string &path) = 0;
      /**
       * @brief Check whether an asset exists without loading it.
       *
       * @param path Asset path to test.
       * @return true if the asset is available, false otherwise.
       */
      virtual bool hasAsset(const std::string &path) const = 0;
      /**
       * @brief Query whether all assets have finished loading.
       *
       * For synchronous loaders this always returns true.  Async loaders may
       * return false while background loading is in progress.
       *
       * @return true when the loader is ready to serve all assets.
       */
      virtual bool isDoneLoading() const = 0;

      /**
       * @brief Return an opaque token that changes when @p path's contents change.
       *
       * Only meaningful for equality comparison against a previously returned
       * value for the same path.  Not a timestamp, not ordered, not a counter.
       *
       * Zero is reserved to mean "no such asset".  Implementations must return 0
       * for any path that is absent or unreadable, and must never return 0 for an
       * asset that getAsset() could successfully load.  A loader that cannot track
       * changes should still return a stable nonzero value for assets it has —
       * returning 0 marks them permanently missing and disables hot reload.
       *
       * @param path Asset path to query.
       * @return Nonzero revision token, or 0 if the asset is unavailable.
       */
      virtual uint64_t getAssetRevision(const std::string &path) const = 0;
  };

}
