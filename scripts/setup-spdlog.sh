#!/bin/bash

# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#
# SPDX-License-Identifier: MIT

set -e
set -o pipefail

GIT_REPOSITORY="https://github.com/gabime/spdlog.git"
GIT_TAG="v1.x"
GIT_SHALLOW=true
BUILD_DIR="build"
SPDLOG_DIR="$1"
if [ -z "$SPDLOG_DIR" ]; then
    echo "Usage: $0 <path_to_clone>"
    exit 1
fi

if [ -d "$SPDLOG_DIR" ]; then
    echo "Spdlog already cloned in $1."
    exit 0
fi
if [ "$GIT_SHALLOW" = true ]; then
    echo "Performing a shallow clone of the repository..."
    git clone --branch "$GIT_TAG" --depth 1 "$GIT_REPOSITORY" "$1"
else
    echo "Cloning the full repository..."
    git clone --branch "$GIT_TAG" "$GIT_REPOSITORY" "$1"
fi

if [ $? -ne 0 ]; then
    echo "Failed to clone the repository."
    exit 1
else
    echo "Repository cloned successfully."
fi

cd "$1" || { echo "Failed to navigate to the cloned directory."; exit 1; }

if [ ! -d "$BUILD_DIR" ]; then
    mkdir "$BUILD_DIR"
fi

cd "$BUILD_DIR" || { echo "Failed to create or navigate to build directory."; exit 1; }

echo "Configuring Release build..."
cmake -DCMAKE_BUILD_TYPE=Release ..
if [ $? -ne 0 ]; then
    echo "Failed to configure Release build."
    exit 1
fi

echo "Building Release binaries..."
cmake --build . --config Release
if [ $? -ne 0 ]; then
    echo "Failed to build Release binaries."
    exit 1
else
    echo "Release binaries built successfully."
fi

echo "Configuring Debug build..."
cmake -DCMAKE_BUILD_TYPE=Debug ..
if [ $? -ne 0 ]; then
    echo "Failed to configure Debug build."
    exit 1
fi

echo "Building Debug binaries..."
cmake --build . --config Debug
if [ $? -ne 0 ]; then
    echo "Failed to build Debug binaries."
    exit 1
else
    echo "Debug binaries built successfully."
fi

exit 0
