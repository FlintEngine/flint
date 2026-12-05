// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/core/api.h"

#include <filesystem>

namespace Flint {
  /**
   * @class DynamicLibrary
   * @brief RAII wrapper for loading, inspecting, and unloading shared libraries.
   *
   * Supports DLL (Windows), SO (Linux), and DYLIB (macOS) libraries.
   * Owns the library handle and releases it on destruction.
   *
   * Library ownership may be transferred through move operations.
   *
   * @see GameModuleLoader
   */
  class DynamicLibrary {
    public:
      DynamicLibrary() = default;
      FLINT_API ~DynamicLibrary();

      DynamicLibrary(const DynamicLibrary &) = delete;
      DynamicLibrary &operator=(const DynamicLibrary &) = delete;

      FLINT_API                 DynamicLibrary(DynamicLibrary &&other) noexcept;
      FLINT_API DynamicLibrary &operator=(DynamicLibrary &&other) noexcept;

      /**
       * @brief Load a shared library and log any failures
       *
       *  Replaces the currently loaded library only if loading succeeds.
       *
       * @param path Shared library's path.
       * @return true if the library was successfully loaded.
       */
      FLINT_API bool load(const std::filesystem::path &path);

      /**
       * @brief Attempt to load a shared library without logging failures.
       *
       * Preserves the currently loaded library if loading fails.
       *
       * @param path Shared library's path.
       * @return true if the library was successfully loaded.
       */
      FLINT_API bool tryLoad(const std::filesystem::path &path);

      /**
       * @brief Release the currently loaded library.
       *
       * @warning Previously resolved symbols must not be used after their owning
       * library has been unloaded.
       */
      FLINT_API void unload();

      /**
       * @brief Resolve an exported symbol from the loaded library.
       *
       * @tparam T Pointer type corresponding to the exported symbol
       * @param name Name of the exported symbol.
       * @return Symbol pointer, or nullptr if the symbol cannot be resolved
       *  or no library is loaded.
       *
       * @warning The caller must ensure that T matches the symbol's actual type and that the
       * library remains loaded while the symbol is in use.
       */
      template <typename T>
      T getSymbol(const char *name) const {
        return reinterpret_cast<T>(getSymbolAddress(name));
      }

      /** @brief Return whether this instance owns a loaded library. */
      [[nodiscard]] FLINT_API bool isLoaded() const;

    private:
      bool            loadImpl(const std::filesystem::path &path, bool logFailure);
      FLINT_API void *getSymbolAddress(const char *name) const;

      void *m_handle = nullptr;
  };
}
