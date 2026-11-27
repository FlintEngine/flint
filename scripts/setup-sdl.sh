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

if [ ! -e "$SDL_DIR/.git" ] || [ "$(git -C "$SDL_DIR" tag --points-at HEAD --list "$GIT_TAG")" != "$GIT_TAG" ]; then
    echo "Error: SDL3 checkout does not match $GIT_TAG."
    echo "Fetch and check out the required tag, then run setup again."
    exit 1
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

has_build_artifact() {
    local build_dir="$1"
    local config="$2"
    if [ "$config" == "Debug" ]; then
        [ -f "$build_dir/libSDL3.so" ] || [ -f "$build_dir/libSDL3.dylib" ]
    else
        [ -f "$build_dir/libSDL3.a" ] || [ -f "$build_dir/libSDL3-static.a" ]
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
            "SDL3Config.cmake" \
            "SDL3sharedTargets.cmake" \
            "SDL3sharedTargets-debug.cmake"; then
        echo "SDL3 Debug already built for $GIT_TAG. Skipping (use --force to rebuild)."
        return 0
    fi

    rm -f "$INSTALL_PREFIX/.built-debug"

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

    if ! has_build_artifact "$DEBUG_BUILD_DIR" Debug; then
        echo "Error: Expected SDL3 Debug build artifact missing in $DEBUG_BUILD_DIR."
        return 1
    fi

    printf '%s\n' "$GIT_TAG" > "$INSTALL_PREFIX/.built-debug"
}

build_release() {
    if [ -f "$INSTALL_PREFIX/.built-release" ] &&
        grep -Fxq -- "$GIT_TAG" "$INSTALL_PREFIX/.built-release" &&
        has_build_artifact "$RELEASE_BUILD_DIR" Release &&
        has_install_files \
            "SDL3Config.cmake" \
            "SDL3staticTargets.cmake" \
            "SDL3staticTargets-release.cmake"; then
        echo "SDL3 Release already built for $GIT_TAG. Skipping (use --force to rebuild)."
        return 0
    fi

    rm -f "$INSTALL_PREFIX/.built-release"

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

    if ! has_build_artifact "$RELEASE_BUILD_DIR" Release; then
        echo "Error: Expected SDL3 Release build artifact missing in $RELEASE_BUILD_DIR."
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

echo "SDL build and installation complete."
