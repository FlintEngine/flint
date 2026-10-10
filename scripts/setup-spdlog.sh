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
    echo "Usage: $0 <path_to_clone>"
    exit 1
fi

if [ -d "$SPDLOG_DIR" ]; then
    echo "spdlog already cloned in $SPDLOG_DIR."
    exit 0
fi

echo "Cloning spdlog into $SPDLOG_DIR..."
if [ "$GIT_SHALLOW" = true ]; then
    git clone --branch "$GIT_TAG" --depth 1 "$GIT_REPOSITORY" "$SPDLOG_DIR"
else
    git clone --branch "$GIT_TAG" "$GIT_REPOSITORY" "$SPDLOG_DIR"
fi

cd "$SPDLOG_DIR"
SRC_DIR="$(pwd)"
DEBUG_BUILD_DIR="$SRC_DIR/$BUILD_DIR/Debug"
RELEASE_BUILD_DIR="$SRC_DIR/$BUILD_DIR/Release"

PLATFORM_FLAGS=()
if [[ "$OSTYPE" == "darwin"* ]]; then
    echo "macOS detected."
    PLATFORM_FLAGS+=(-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64")
fi

echo "Configuring spdlog Release..."
cmake -S "$SRC_DIR" -B "$RELEASE_BUILD_DIR" \
      -DCMAKE_BUILD_TYPE=Release \
      "${PLATFORM_FLAGS[@]}"

echo "Building spdlog Release..."
cmake --build "$RELEASE_BUILD_DIR" --parallel

echo "Configuring spdlog Debug..."
cmake -S "$SRC_DIR" -B "$DEBUG_BUILD_DIR" \
      -DCMAKE_BUILD_TYPE=Debug \
      "${PLATFORM_FLAGS[@]}"

echo "Building spdlog Debug..."
cmake --build "$DEBUG_BUILD_DIR" --parallel

echo "spdlog build complete."