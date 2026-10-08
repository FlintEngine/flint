#!/bin/bash

# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#
# SPDX-License-Identifier: MIT

GIT_REPOSITORY="https://github.com/libsdl-org/SDL_ttf.git"
GIT_TAG="release-3.2.2"
SDL_TTF_DIR="$1"
BUILD_DIR="build"
INSTALL_DIR="install"
SDL_INSTALL_PREFIX="../sdl/install"

if [ -z "$SDL_TTF_DIR" ]; then
    echo "Usage: $0 <path_to_clone>"
    exit 1
fi

if [ -d "$SDL_TTF_DIR" ]; then
    echo "SDL TTF already cloned in $1."
    exit 0
fi

echo "Cloning SDL_ttf into $SDL_TTF_DIR..."
git clone --recurse-submodules -j4 --branch "$GIT_TAG" --depth 1 "$GIT_REPOSITORY" "$SDL_TTF_DIR"

cd "$SDL_TTF_DIR"
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

if [[ "$OSTYPE" == "darwin"* ]]; then
    echo "macOS detected. Configuring with macOS-specific flags..."
    cmake -DBUILD_SHARED_LIBS=ON \
          -DSDLTTF_VENDORED=ON \
          -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
          -DCMAKE_PREFIX_PATH="$SDL_INSTALL_PREFIX" \
          -DCMAKE_BUILD_TYPE=Debug \
          -DCMAKE_INSTALL_PREFIX="../$INSTALL_DIR" ..
else
    echo "Linux or Windows detected. Configuring with default flags..."
    cmake -DBUILD_SHARED_LIBS=ON \
          -DCMAKE_PREFIX_PATH="$SDL_INSTALL_PREFIX" \
          -DCMAKE_BUILD_TYPE=Debug \
          -DCMAKE_INSTALL_PREFIX="../$INSTALL_DIR" ..
fi

echo "Building Debug..."
cmake --build . --config Debug
echo "Installing Debug..."
cmake --install . --config Debug

if [[ "$OSTYPE" == "darwin"* ]]; then
    echo "macOS detected. Configuring with macOS-specific flags..."
    cmake -DBUILD_SHARED_LIBS=OFF \
          -DSDLTTF_VENDORED=ON \
          -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
          -DCMAKE_PREFIX_PATH="$SDL_INSTALL_PREFIX" \
          -DCMAKE_BUILD_TYPE=Release \
          -DCMAKE_INSTALL_PREFIX="../$INSTALL_DIR" ..
else
    echo "Linux or Windows detected. Configuring with default flags..."
    cmake -DBUILD_SHARED_LIBS=OFF \
          -DCMAKE_PREFIX_PATH="$SDL_INSTALL_PREFIX" \
          -DCMAKE_BUILD_TYPE=Release \
          -DCMAKE_INSTALL_PREFIX="../$INSTALL_DIR" ..
fi


echo "Building Release..."
cmake --build . --config Release
echo "Installing Release..."
cmake --install . --config Release

echo "Build and installation complete."
