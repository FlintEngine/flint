// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/platform/dynamic-library.h"

#include "flint/core/log.h"

#ifdef _WIN32
  #include <Windows.h>
#endif

namespace Flint {

  DynamicLibrary::~DynamicLibrary() {
    unload();
  }

  DynamicLibrary::DynamicLibrary(DynamicLibrary &&other) noexcept
    : m_handle(std::exchange(other.m_handle, nullptr)) {
  }

  DynamicLibrary &DynamicLibrary::operator=(DynamicLibrary &&other) noexcept {
    if (this == &other) {
      return *this;
    }

    unload();
    m_handle = std::exchange(other.m_handle, nullptr);

    return *this;
  }

  bool DynamicLibrary::load(const std::filesystem::path &path) {
#ifdef _WIN32
    m_handle = reinterpret_cast<void *>(LoadLibraryW(path.c_str()));

    if (!m_handle) {
      const DWORD error = GetLastError();
      FLINT_ENGINE_ERROR("LoadLibrary failed for '{}': Windows error {}", path.string(), error);
      return false;
    }
#endif

    return true;
  }

  void DynamicLibrary::unload() {
#ifdef _WIN32
    if (!m_handle) {
      return;
    }

    FreeLibrary(reinterpret_cast<HMODULE>(m_handle));
    m_handle = nullptr;
#endif
  }

  void *DynamicLibrary::getSymbolAddress(const char *name) const {
#ifdef _WIN32
    if (!m_handle) {
      return nullptr;
    }

    return reinterpret_cast<void *>(GetProcAddress(reinterpret_cast<HMODULE>(m_handle), name));
#else
    return nullptr;
#endif
  }

  bool DynamicLibrary::isLoaded() const {
    return m_handle != nullptr;
  }

}
