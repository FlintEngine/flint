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

if [ ! -e "$SDL_IMAGE_DIR/.git" ] || [ "$(git -C "$SDL_IMAGE_DIR" tag --points-at HEAD --list "$GIT_TAG")" != "$GIT_TAG" ]; then
    echo "Error: SDL_image checkout does not match $GIT_TAG."
    echo "Fetch and check out the required tag, then run setup again."
    exit 1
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

has_build_artifact() {
    local build_dir="$1"
    local config="$2"
    if [ "$config" == "Debug" ]; then
        [ -f "$build_dir/libSDL3_image.so" ] || [ -f "$build_dir/libSDL3_image.dylib" ]
    else
        [ -f "$build_dir/libSDL3_image.a" ] || [ -f "$build_dir/libSDL3_image-static.a" ]
    fi
}

has_install_files() {
    local file

    for file in "$@"; do
        if [ -z "$(find "$INSTALL_PREFIX" -type f -name "$file" -print)" ]; then
            return 1
        fi
    done

    return 0
}

build_debug() {
    if [ -f "$INSTALL_PREFIX/.built-debug" ] &&
        grep -Fxq -- "$GIT_TAG" "$INSTALL_PREFIX/.built-debug" &&
        has_build_artifact "$DEBUG_BUILD_DIR" Debug &&
        has_install_files \
            "SDL3_imageConfig.cmake" \
            "SDL3_image-shared-targets.cmake" \
            "SDL3_image-shared-targets-debug.cmake"; then
        echo "SDL_image Debug already built for $GIT_TAG. Skipping (use --force to rebuild)."
        return 0
    fi

    rm -f "$INSTALL_PREFIX/.built-debug"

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

    if ! has_build_artifact "$DEBUG_BUILD_DIR" Debug; then
        echo "Error: Expected SDL_image Debug build artifact missing in $DEBUG_BUILD_DIR."
        return 1
    fi

    printf '%s\n' "$GIT_TAG" > "$INSTALL_PREFIX/.built-debug"
}

build_release() {
    if [ -f "$INSTALL_PREFIX/.built-release" ] &&
        grep -Fxq -- "$GIT_TAG" "$INSTALL_PREFIX/.built-release" &&
        has_build_artifact "$RELEASE_BUILD_DIR" Release &&
        has_install_files \
            "SDL3_imageConfig.cmake" \
            "SDL3_image-static-targets.cmake" \
            "SDL3_image-static-targets-release.cmake"; then
        echo "SDL_image Release already built for $GIT_TAG. Skipping (use --force to rebuild)."
        return 0
    fi

    rm -f "$INSTALL_PREFIX/.built-release"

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

    if ! has_build_artifact "$RELEASE_BUILD_DIR" Release; then
        echo "Error: Expected SDL_image Release build artifact missing in $RELEASE_BUILD_DIR."
        return 1
    fi

    printf '%s\n' "$GIT_TAG" > "$INSTALL_PREFIX/.built-release"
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
