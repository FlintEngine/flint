#!/bin/bash

# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#
# SPDX-License-Identifier: MIT
set -e
set -o pipefail

GIT_REPOSITORY="https://github.com/libsdl-org/SDL_mixer.git"
GIT_TAG="release-3.2.4"
BUILD_DIR="build"
INSTALL_DIR="install"
SDL_MIXER_DIR="$1"

if [ -z "$SDL_MIXER_DIR" ]; then
    echo "Usage: $0 <path_to_clone>"
    exit 1
fi

if [ -d "$SDL_MIXER_DIR" ]; then
    echo "SDL_mixer already cloned in $SDL_MIXER_DIR."
    exit 0
fi

echo "Cloning SDL_mixer into $SDL_MIXER_DIR..."
git clone --branch "$GIT_TAG" --depth 1 "$GIT_REPOSITORY" "$SDL_MIXER_DIR"

cd "$SDL_MIXER_DIR"
SRC_DIR="$(pwd)"
INSTALL_PREFIX="$SRC_DIR/$INSTALL_DIR"
SDL_INSTALL_PREFIX="$SRC_DIR/../sdl/install"
DEBUG_BUILD_DIR="$SRC_DIR/$BUILD_DIR/Debug"
RELEASE_BUILD_DIR="$SRC_DIR/$BUILD_DIR/Release"

PLATFORM_FLAGS=()
if [[ "$OSTYPE" == "darwin"* ]]; then
    echo "macOS detected."
    PLATFORM_FLAGS+=(-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64")
fi

echo "Configuring SDL_mixer Debug..."
cmake -S "$SRC_DIR" -B "$DEBUG_BUILD_DIR" \
      -DBUILD_SHARED_LIBS=ON \
      -DSDLMIXER_VENDORED=OFF \
      -DCMAKE_PREFIX_PATH="$SDL_INSTALL_PREFIX" \
      -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_INSTALL_PREFIX="$INSTALL_PREFIX" \
      "${PLATFORM_FLAGS[@]}"

echo "Building SDL_mixer Debug..."
cmake --build "$DEBUG_BUILD_DIR" --parallel

echo "Installing SDL_mixer Debug..."
cmake --install "$DEBUG_BUILD_DIR"

echo "Configuring SDL_mixer Release..."
cmake -S "$SRC_DIR" -B "$RELEASE_BUILD_DIR" \
      -DBUILD_SHARED_LIBS=OFF \
      -DSDLMIXER_VENDORED=OFF \
      -DCMAKE_PREFIX_PATH="$SDL_INSTALL_PREFIX" \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX="$INSTALL_PREFIX" \
      "${PLATFORM_FLAGS[@]}"

echo "Building SDL_mixer Release..."
cmake --build "$RELEASE_BUILD_DIR" --parallel

echo "Installing SDL_mixer Release..."
cmake --install "$RELEASE_BUILD_DIR"

echo "SDL_mixer build and installation complete."