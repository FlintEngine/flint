// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2025-2026 Manuel Osorio

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <flint/core/application.h>
#include <flint/core/log.h>

namespace {
  void logVersion(const char *name, int version) {
    FLINT_APP_INFO("{}: {}.{}.{}", name, SDL_VERSIONNUM_MAJOR(version),
                   SDL_VERSIONNUM_MINOR(version), SDL_VERSIONNUM_MICRO(version));
  }
}

int main() {
  Flint::Log::init("FlintSDK Validation", Flint::LOG_LEVEL::Info, Flint::LOG_LEVEL::Info);

  FLINT_APP_INFO("Flint SDK initialized");

  logVersion("SDL3", SDL_GetVersion());
  logVersion("SDL3_image", IMG_Version());
  logVersion("SDL3_ttf", TTF_Version());
  logVersion("SDL3_mixer", MIX_Version());

  FLINT_APP_INFO("SDK Validation Test passed");

  return 0;
}
