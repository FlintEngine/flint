#!/bin/bash

# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#
# SPDX-License-Identifier: MIT

set -e
set -o pipefail

GIT_REPOSITORY="https://github.com/libsdl-org/SDL_ttf.git"
GIT_TAG="release-3.2.2"
SDL_TTF_DIR="$1"
BUILD_DIR="build"
INSTALL_DIR="install"

if [ -z "$SDL_TTF_DIR" ]; then
    echo "Usage: $0 <path_to_clone>"
    exit 1
fi

if [ -d "$SDL_TTF_DIR" ]; then
    echo "SDL_ttf already cloned in $SDL_TTF_DIR."
    exit 0
fi

echo "Cloning SDL_ttf into $SDL_TTF_DIR..."
git clone --recurse-submodules -j4 --branch "$GIT_TAG" --depth 1 "$GIT_REPOSITORY" "$SDL_TTF_DIR"

cd "$SDL_TTF_DIR"
SRC_DIR="$(pwd)"
SDL_INSTALL_PREFIX="$SRC_DIR/../sdl/install"
INSTALL_PREFIX="$SRC_DIR/$INSTALL_DIR"
DEBUG_BUILD_DIR="$SRC_DIR/$BUILD_DIR/Debug"
RELEASE_BUILD_DIR="$SRC_DIR/$BUILD_DIR/Release"

PLATFORM_FLAGS=()
if [[ "$OSTYPE" == "darwin"* ]]; then
    echo "macOS detected."
    PLATFORM_FLAGS+=(-DSDLTTF_VENDORED=ON -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64")
fi

echo "Configuring SDL_ttf Debug..."
cmake -S "$SRC_DIR" -B "$DEBUG_BUILD_DIR" \
      -DBUILD_SHARED_LIBS=ON \
      -DCMAKE_PREFIX_PATH="$SDL_INSTALL_PREFIX" \
      -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_INSTALL_PREFIX="$INSTALL_PREFIX" \
      "${PLATFORM_FLAGS[@]}"

echo "Building SDL_ttf Debug..."
cmake --build "$DEBUG_BUILD_DIR" --parallel

echo "Installing SDL_ttf Debug..."
cmake --install "$DEBUG_BUILD_DIR"

echo "Configuring SDL_ttf Release..."
cmake -S "$SRC_DIR" -B "$RELEASE_BUILD_DIR" \
      -DBUILD_SHARED_LIBS=OFF \
      -DCMAKE_PREFIX_PATH="$SDL_INSTALL_PREFIX" \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX="$INSTALL_PREFIX" \
      "${PLATFORM_FLAGS[@]}"

echo "Building SDL_ttf Release..."
cmake --build "$RELEASE_BUILD_DIR" --parallel

echo "Installing SDL_ttf Release..."
cmake --install "$RELEASE_BUILD_DIR"

echo "SDL_ttf build and installation complete."