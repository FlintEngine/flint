// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#include "flint/platform/dynamic-library.h"

#include "flint/core/log.h"

#include <utility>

#ifdef _WIN32
  #include <Windows.h>
#else
  #include <dlfcn.h>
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
    return loadImpl(path, true);
  }

  bool DynamicLibrary::tryLoad(const std::filesystem::path &path) {
    return loadImpl(path, false);
  }

  bool DynamicLibrary::loadImpl(const std::filesystem::path &path, bool logFailure) {
#ifdef _WIN32
    void *newHandle = reinterpret_cast<void *>(LoadLibraryW(path.c_str()));

    if (!newHandle) {
      if (logFailure) {
        const DWORD error = GetLastError();

        FLINT_ENGINE_ERROR("LoadLibrary failed for '{}': Windows error {}", path.string(), error);
      }

      return false;
    }
#else
    void *newHandle = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);

    if (!newHandle) {
      if (logFailure) {
        const char *error = dlerror();

        FLINT_ENGINE_ERROR("dlopen failed for '{}': {}", path.string(),
                           error ? error : "unknown error");
      }

      return false;
    }
#endif

    unload();
    m_handle = newHandle;

    return true;
  }

  void DynamicLibrary::unload() {
    if (!m_handle) {
      return;
    }
#ifdef _WIN32
    FreeLibrary(reinterpret_cast<HMODULE>(m_handle));
#else
    dlclose(m_handle);
#endif
    m_handle = nullptr;
  }

  void *DynamicLibrary::getSymbolAddress(const char *name) const {
    if (!m_handle) {
      return nullptr;
    }
#ifdef _WIN32
    return reinterpret_cast<void *>(GetProcAddress(reinterpret_cast<HMODULE>(m_handle), name));
#else
    dlerror();

    void *symbol = dlsym(m_handle, name);

    if (const char *error = dlerror()) {
      FLINT_ENGINE_ERROR("dlsym failed for '{}': {}", name, error);

      return nullptr;
    }

    return symbol;
#endif
  }

  bool DynamicLibrary::isLoaded() const {
    return m_handle != nullptr;
  }

}
