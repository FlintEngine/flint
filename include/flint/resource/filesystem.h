// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/core/api.h"
#include "flint/core/asset-loader.h"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace Flint {

  /**
   * @brief Disk-backed implementation of @ref IAssetLoader.
   *
   * Loads assets from a directory tree rooted at the path given to the
   * constructor. All asset paths are relative to that root; paths with a root
   * name or root directory are rejected, as are paths whose canonical form
   * resolves outside the root (including via symlinks).
   *
   * Revision tracking uses file modification time, so changes are detected
   * without re-reading contents. See getAssetRevision().
   *
   * Thread safety
   * -------------
   * No internal synchronisation; concurrent calls require external locking.
   */
  class FileSystem final : public IAssetLoader {
    public:
      /**
       * @brief Construct a FileSystem rooted at @p root.
       *
       * @param root Directory that acts as the asset root. May be absolute or
       *             relative to the process working directory.
       */
      explicit FileSystem(std::filesystem::path root)
        : m_root(std::move(root)) {
      }

      /**
       * @brief Read the entire file at @p path and return its bytes.
       *
       * Opened in binary mode.
       *
       * @param path Asset path relative to the root directory.
       * @return Vector containing the complete file contents.
       * @throws std::runtime_error if the file cannot be opened, its size cannot be
       *         determined, the read fails, or @p path is invalid.
       */
      FLINT_API std::vector<char> getAsset(const std::string &path) override;

      /**
       * @brief Return the file's last-write-time tick count as a revision.
       *
       * Compare for equality only; the value is not ordered — restoring a backup
       * can move it backward.
       *
       * @param path Asset path relative to the root directory.
       * @return Tick count of `last_write_time`, or 0 if the path is invalid,
       *         absent, not a regular file, or a filesystem error occurs.
       */
      FLINT_API uint64_t getAssetRevision(const std::string &path) const override;

      /**
       * @brief Check whether a regular file exists at @p path.
       *
       * @param path Asset path relative to the root directory.
       * @return @c true if the path resolves to an existing regular file.
       */
      FLINT_API bool hasAsset(const std::string &path) const override;

      /**
       * @brief Always @c true; FileSystem is synchronous with no background loading phase.
       *
       * @return @c true.
       */
      bool isDoneLoading() const override {
        return true;
      }

    private:
      /**
       * @brief Attempt to resolve @p path to an absolute filesystem path.
       *
       * Rejects paths with a root name or root directory component — this covers
       * absolute paths and also Windows drive-relative forms like `C:foo`, which
       * are not absolute but would discard part of the root. Also rejects paths
       * whose canonical form resolves outside @ref m_root, including via symlinks.
       *
       * @param path Asset path to resolve.
       * @return The resolved absolute path, or `std::nullopt` if @p path is
       *         invalid or would escape the root.
       */
      std::optional<std::filesystem::path> tryResolvePath(const std::string &path) const;

      /**
       * @brief Resolve @p path or throw on failure.
       *
       * Delegates to tryResolvePath() and converts a `nullopt` result into a
       * `std::runtime_error`.
       *
       * @param path Asset path to resolve.
       * @return The resolved absolute path.
       * @throws std::runtime_error if @p path is invalid or escapes the root.
       */
      std::filesystem::path resolvePath(const std::string &path) const;

      /** @brief Root directory; all asset paths are resolved relative to this. */
      std::filesystem::path m_root;
  };

}
