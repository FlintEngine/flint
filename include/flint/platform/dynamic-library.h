// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#pragma once

#include <filesystem>

namespace Flint {
  class DynamicLibrary {
    public:
      DynamicLibrary() = default;
      ~DynamicLibrary();

      DynamicLibrary(const DynamicLibrary &) = delete;
      DynamicLibrary &operator=(const DynamicLibrary &) = delete;

      DynamicLibrary(DynamicLibrary &&other) noexcept;
      DynamicLibrary &operator=(DynamicLibrary &&other) noexcept;

      bool load(const std::filesystem::path &path);
      bool tryLoad(const std::filesystem::path &path);
      void unload();

      template <typename T>
      T getSymbol(const char *name) const {
        return reinterpret_cast<T>(getSymbolAddress(name));
      }

      [[nodiscard]] bool isLoaded() const;

    private:
      bool  loadImpl(const std::filesystem::path &path, bool logFailure);
      void *getSymbolAddress(const char *name) const;

      void *m_handle = nullptr;
  };
}
