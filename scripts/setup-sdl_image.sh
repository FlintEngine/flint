#!/bin/bash

# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#
# SPDX-License-Identifier: MIT

set -e
set -o pipefail

GIT_REPOSITORY="https://github.com/libsdl-org/SDL_image.git"
GIT_TAG="release-3.4.4"
BUILD_DIR="build"
INSTALL_DIR="install"
SDL_IMAGE_DIR="$1"

if [ -z "$SDL_IMAGE_DIR" ]; then
    echo "Usage: $0 <path_to_clone> [Debug|Release|All] [--force]"
    exit 1
fi
shift

CONFIG="All"
FORCE=0

for arg in "$@"; do
    case "$arg" in
        --force|-f) FORCE=1 ;;
        [Dd][Ee][Bb][Uu][Gg]) CONFIG="Debug" ;;
        [Rr][Ee][Ll][Ee][Aa][Ss][Ee]) CONFIG="Release" ;;
        [Aa][Ll][Ll]) CONFIG="All" ;;
        *)
            echo "Usage: $0 <path_to_clone> [Debug|Release|All] [--force]"
            exit 1
            ;;
    esac
done

if [ ! -d "$SDL_IMAGE_DIR" ]; then
    echo "Cloning SDL_image into $SDL_IMAGE_DIR..."
    git clone --recurse-submodules -j9 --branch "$GIT_TAG" --depth 1 "$GIT_REPOSITORY" "$SDL_IMAGE_DIR"
else
    echo "SDL_image already cloned in $SDL_IMAGE_DIR."
fi

cd "$SDL_IMAGE_DIR"
SRC_DIR="$(pwd)"
INSTALL_PREFIX="$SRC_DIR/$INSTALL_DIR"
SDL_INSTALL_PREFIX="$SRC_DIR/../sdl/install"
DEBUG_BUILD_DIR="$SRC_DIR/$BUILD_DIR/Debug"
RELEASE_BUILD_DIR="$SRC_DIR/$BUILD_DIR/Release"

if [ ! -d "$SDL_INSTALL_PREFIX" ]; then
    echo "SDL3 install directory not found at $SDL_INSTALL_PREFIX. Build SDL3 first."
    exit 1
fi

if [ "$FORCE" -eq 1 ]; then
    echo "Force rebuild enabled for SDL_image ($CONFIG)..."
    if [ "$CONFIG" == "All" ]; then
        rm -rf "$DEBUG_BUILD_DIR" "$RELEASE_BUILD_DIR" "$INSTALL_PREFIX"
    elif [ "$CONFIG" == "Debug" ]; then
        rm -rf "$DEBUG_BUILD_DIR" "$INSTALL_PREFIX/.built-debug"
    elif [ "$CONFIG" == "Release" ]; then
        rm -rf "$RELEASE_BUILD_DIR" "$INSTALL_PREFIX/.built-release"
    fi
fi

PLATFORM_FLAGS=()
if [[ "$OSTYPE" == "darwin"* ]]; then
    echo "macOS detected."
    PLATFORM_FLAGS+=(-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64")
fi

build_debug() {
    if [ -f "$INSTALL_PREFIX/.built-debug" ]; then
        echo "SDL_image Debug already built. Skipping (use --force to rebuild)."
        return 0
    fi

    echo "Configuring SDL_image Debug..."
    cmake -S "$SRC_DIR" -B "$DEBUG_BUILD_DIR" \
          -DBUILD_SHARED_LIBS=ON \
          -DSDLIMAGE_AVIF=OFF \
          -DCMAKE_PREFIX_PATH="$SDL_INSTALL_PREFIX" \
          -DCMAKE_BUILD_TYPE=Debug \
          -DCMAKE_INSTALL_PREFIX="$INSTALL_PREFIX" \
          "${PLATFORM_FLAGS[@]}"

    echo "Building SDL_image Debug..."
    cmake --build "$DEBUG_BUILD_DIR" --parallel

    echo "Installing SDL_image Debug..."
    cmake --install "$DEBUG_BUILD_DIR"

    touch "$INSTALL_PREFIX/.built-debug"
}

build_release() {
    if [ -f "$INSTALL_PREFIX/.built-release" ]; then
        echo "SDL_image Release already built. Skipping (use --force to rebuild)."
        return 0
    fi

    echo "Configuring SDL_image Release..."
    cmake -S "$SRC_DIR" -B "$RELEASE_BUILD_DIR" \
          -DBUILD_SHARED_LIBS=OFF \
          -DSDLIMAGE_AVIF=OFF \
          -DCMAKE_PREFIX_PATH="$SDL_INSTALL_PREFIX" \
          -DCMAKE_BUILD_TYPE=Release \
          -DCMAKE_INSTALL_PREFIX="$INSTALL_PREFIX" \
          "${PLATFORM_FLAGS[@]}"

    echo "Building SDL_image Release..."
    cmake --build "$RELEASE_BUILD_DIR" --parallel

    echo "Installing SDL_image Release..."
    cmake --install "$RELEASE_BUILD_DIR"

    touch "$INSTALL_PREFIX/.built-release"
}

if [ "$CONFIG" == "Debug" ]; then
    build_debug
elif [ "$CONFIG" == "Release" ]; then
    build_release
else
    build_debug
    build_release
fi

echo "SDL_image build and installation complete."