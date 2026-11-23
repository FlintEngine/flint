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

if [ ! -d "$SDL_DIR" ]; then
    echo "Cloning SDL into $SDL_DIR..."
    if [ "$GIT_SHALLOW" = true ]; then
        git clone --branch "$GIT_TAG" --depth 1 "$GIT_REPOSITORY" "$SDL_DIR"
    else
        git clone --branch "$GIT_TAG" "$GIT_REPOSITORY" "$SDL_DIR"
    fi
else
    echo "SDL already cloned in $SDL_DIR."
fi

cd "$SDL_DIR"
SRC_DIR="$(pwd)"
INSTALL_PREFIX="$SRC_DIR/$INSTALL_DIR"
DEBUG_BUILD_DIR="$SRC_DIR/$BUILD_DIR/Debug"
RELEASE_BUILD_DIR="$SRC_DIR/$BUILD_DIR/Release"

if [ "$FORCE" -eq 1 ]; then
    echo "Force rebuild enabled for SDL3 ($CONFIG)..."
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
elif [[ "$OSTYPE" == "linux-gnu"* ]]; then
    echo "Linux detected."
    PLATFORM_FLAGS+=(-DSDL_X11_XSCRNSAVER=OFF -DSDL_X11_XTEST=OFF)
else
    echo "Unsupported OS type: $OSTYPE"
    exit 1
fi

build_debug() {
    if [ -f "$INSTALL_PREFIX/.built-debug" ]; then
        echo "SDL3 Debug already built. Skipping (use --force to rebuild)."
        return 0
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

    touch "$INSTALL_PREFIX/.built-debug"
}

build_release() {
    if [ -f "$INSTALL_PREFIX/.built-release" ]; then
        echo "SDL3 Release already built. Skipping (use --force to rebuild)."
        return 0
    fi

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

echo "SDL build and installation complete."