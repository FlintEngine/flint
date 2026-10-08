#!/bin/bash

# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#
# SPDX-License-Identifier: MIT

GIT_REPOSITORY="https://github.com/libsdl-org/SDL_mixer.git"
GIT_TAG="release-3.2.4"
SDL_MIXER_DIR="$1"
BUILD_DIR="build"
INSTALL_DIR="install"
SDL_INSTALL_PREFIX="../sdl/install"

if [ -z "$SDL_MIXER_DIR" ]; then
    echo "Usage: $0 <path_to_clone>"
    exit 1
fi

if [ -d "$SDL_MIXER_DIR" ]; then
    echo "SDL Mixer already cloned in $1."
    exit 0
fi

echo "Cloning SDL_mixer into $1..."
if [ "$GIT_SHALLOW" = true ]; then
    git clone --branch "$GIT_TAG" --depth 1 "$GIT_REPOSITORY" "$1"
else
    git clone --branch "$GIT_TAG" "$GIT_REPOSITORY" "$1"
fi

cd "$SDL_MIXER_DIR"
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

if [[ "$OSTYPE" == "darwin"* ]]; then
    echo "macOS detected. Configuring with macOS-specific flags..."
    cmake -DBUILD_SHARED_LIBS=ON \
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
