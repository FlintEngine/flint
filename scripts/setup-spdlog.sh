#!/bin/bash

# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#
# SPDX-License-Identifier: MIT

set -e
set -o pipefail

GIT_REPOSITORY="https://github.com/gabime/spdlog.git"
GIT_TAG="v1.17.0"
GIT_SHALLOW=true
BUILD_DIR="build"

SPDLOG_DIR="$1"

if [ -z "$SPDLOG_DIR" ]; then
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

if [ ! -d "$SPDLOG_DIR" ]; then
    echo "Cloning spdlog into $SPDLOG_DIR..."
    if [ "$GIT_SHALLOW" = true ]; then
        git clone --branch "$GIT_TAG" --depth 1 "$GIT_REPOSITORY" "$SPDLOG_DIR"
    else
        git clone --branch "$GIT_TAG" "$GIT_REPOSITORY" "$SPDLOG_DIR"
    fi
else
    echo "spdlog already cloned in $SPDLOG_DIR."
fi

if [ ! -e "$SPDLOG_DIR/.git" ] || [ "$(git -C "$SPDLOG_DIR" tag --points-at HEAD --list "$GIT_TAG")" != "$GIT_TAG" ]; then
    echo "Error: spdlog checkout does not match $GIT_TAG."
    echo "Fetch and check out the required tag, then run setup again."
    exit 1
fi

cd "$SPDLOG_DIR"
SRC_DIR="$(pwd)"
DEBUG_BUILD_DIR="$SRC_DIR/$BUILD_DIR/Debug"
RELEASE_BUILD_DIR="$SRC_DIR/$BUILD_DIR/Release"

if [ "$FORCE" -eq 1 ]; then
    echo "Force rebuild enabled for spdlog ($CONFIG)..."
    if [ "$CONFIG" == "All" ]; then
        rm -rf "$DEBUG_BUILD_DIR" "$RELEASE_BUILD_DIR"
    elif [ "$CONFIG" == "Debug" ]; then
        rm -rf "$DEBUG_BUILD_DIR"
    elif [ "$CONFIG" == "Release" ]; then
        rm -rf "$RELEASE_BUILD_DIR"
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
        [ -f "$build_dir/libspdlogd.a" ]
    else
        [ -f "$build_dir/libspdlog.a" ]
    fi
}

build_debug() {
    if [ -f "$DEBUG_BUILD_DIR/.built-debug" ] &&
        grep -Fxq -- "$GIT_TAG" "$DEBUG_BUILD_DIR/.built-debug" &&
        has_build_artifact "$DEBUG_BUILD_DIR" Debug; then
        echo "spdlog Debug already built for $GIT_TAG. Skipping (use --force to rebuild)."
        return 0
    fi

    rm -f "$DEBUG_BUILD_DIR/.built-debug"

    echo "Configuring spdlog Debug..."
    cmake -S "$SRC_DIR" -B "$DEBUG_BUILD_DIR" \
          -DCMAKE_BUILD_TYPE=Debug \
          "${PLATFORM_FLAGS[@]}"

    echo "Building spdlog Debug..."
    cmake --build "$DEBUG_BUILD_DIR" --parallel

    if ! has_build_artifact "$DEBUG_BUILD_DIR" Debug; then
        echo "Error: Expected spdlog Debug build artifact missing in $DEBUG_BUILD_DIR."
        return 1
    fi

    printf '%s\n' "$GIT_TAG" > "$DEBUG_BUILD_DIR/.built-debug"
}

build_release() {
    if [ -f "$RELEASE_BUILD_DIR/.built-release" ] &&
        grep -Fxq -- "$GIT_TAG" "$RELEASE_BUILD_DIR/.built-release" &&
        has_build_artifact "$RELEASE_BUILD_DIR" Release; then
        echo "spdlog Release already built for $GIT_TAG. Skipping (use --force to rebuild)."
        return 0
    fi

    rm -f "$RELEASE_BUILD_DIR/.built-release"

    echo "Configuring spdlog Release..."
    cmake -S "$SRC_DIR" -B "$RELEASE_BUILD_DIR" \
          -DCMAKE_BUILD_TYPE=Release \
          "${PLATFORM_FLAGS[@]}"

    echo "Building spdlog Release..."
    cmake --build "$RELEASE_BUILD_DIR" --parallel

    if ! has_build_artifact "$RELEASE_BUILD_DIR" Release; then
        echo "Error: Expected spdlog Release build artifact missing in $RELEASE_BUILD_DIR."
        return 1
    fi

    printf '%s\n' "$GIT_TAG" > "$RELEASE_BUILD_DIR/.built-release"
}

if [ "$CONFIG" == "Debug" ]; then
    build_debug
elif [ "$CONFIG" == "Release" ]; then
    build_release
else
    build_release
    build_debug
fi

echo "spdlog build complete."
