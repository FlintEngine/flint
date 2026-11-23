// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include "flint/core/api.h"

#include <filesystem>

namespace Flint {
  class DynamicLibrary {
    public:
      DynamicLibrary() = default;
      FLINT_API ~DynamicLibrary();

      DynamicLibrary(const DynamicLibrary &) = delete;
      DynamicLibrary &operator=(const DynamicLibrary &) = delete;

      FLINT_API                 DynamicLibrary(DynamicLibrary &&other) noexcept;
      FLINT_API DynamicLibrary &operator=(DynamicLibrary &&other) noexcept;

      FLINT_API bool load(const std::filesystem::path &path);
      FLINT_API bool tryLoad(const std::filesystem::path &path);
      FLINT_API void unload();

      template <typename T>
      T getSymbol(const char *name) const {
        return reinterpret_cast<T>(getSymbolAddress(name));
      }

      [[nodiscard]] FLINT_API bool isLoaded() const;

    private:
      bool            loadImpl(const std::filesystem::path &path, bool logFailure);
      FLINT_API void *getSymbolAddress(const char *name) const;

      void *m_handle = nullptr;
  };
}
