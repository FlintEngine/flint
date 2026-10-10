#!/bin/bash

# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#
# SPDX-License-Identifier: MIT

set -e
set -o pipefail

GIT_REPOSITORY="https://github.com/libsdl-org/SDL.git"
GIT_TAG="release-3.4.12"
GIT_SHALLOW=true
BUILD_DIR="build"
INSTALL_DIR="install"

SDL_DIR="$1"

if [ -z "$SDL_DIR" ]; then
    echo "Usage: $0 <path_to_clone>"
    exit 1
fi

if [ -d "$SDL_DIR" ]; then
    echo "SDL already cloned in $SDL_DIR."
    exit 0
fi

echo "Cloning SDL into $SDL_DIR..."
if [ "$GIT_SHALLOW" = true ]; then
    git clone --branch "$GIT_TAG" --depth 1 "$GIT_REPOSITORY" "$SDL_DIR"
else
    git clone --branch "$GIT_TAG" "$GIT_REPOSITORY" "$SDL_DIR"
fi

cd "$SDL_DIR"
SRC_DIR="$(pwd)"
INSTALL_PREFIX="$SRC_DIR/$INSTALL_DIR"
DEBUG_BUILD_DIR="$SRC_DIR/$BUILD_DIR/Debug"
RELEASE_BUILD_DIR="$SRC_DIR/$BUILD_DIR/Release"

PLATFORM_FLAGS=()
if [[ "$OSTYPE" == "darwin"* ]]; then
    echo "macOS detected."
    PLATFORM_FLAGS+=(-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64")
elif [[ "$OSTYPE" == "linux-gnu"* ]]; then
    echo "Linux detected."
    PLATFORM_FLAGS+=(-DSDL_X11_XSCRNSAVER=OFF -DSDL_X11_XTEST=OFF)
else
    echo "Unsupported OS type: $OSTYPE"
    exit 1
fi

echo "Configuring SDL3 Debug..."
cmake -S "$SRC_DIR" -B "$DEBUG_BUILD_DIR" \
      -DSDL_STATIC=OFF -DSDL_SHARED=ON \
      -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_INSTALL_PREFIX="$INSTALL_PREFIX" \
      "${PLATFORM_FLAGS[@]}"

echo "Building SDL3 Debug..."
cmake --build "$DEBUG_BUILD_DIR" --parallel

echo "Installing SDL3 Debug..."
cmake --install "$DEBUG_BUILD_DIR"

echo "Configuring SDL3 Release..."
cmake -S "$SRC_DIR" -B "$RELEASE_BUILD_DIR" \
      -DSDL_STATIC=ON -DSDL_SHARED=OFF \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX="$INSTALL_PREFIX" \
      "${PLATFORM_FLAGS[@]}"

echo "Building SDL3 Release..."
cmake --build "$RELEASE_BUILD_DIR" --parallel

echo "Installing SDL3 Release..."
cmake --install "$RELEASE_BUILD_DIR"

echo "SDL build and installation complete."