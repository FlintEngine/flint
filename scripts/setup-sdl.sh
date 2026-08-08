#!/bin/bash

# SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
#
# SPDX-License-Identifier: MIT

GIT_REPOSITORY="https://github.com/libsdl-org/SDL.git"
GIT_TAG="release-3.4.12"
GIT_SHALLOW=true
BUILD_DIR="build"
INSTALL_DIR="install"

if [ -z "$1" ]; then
    echo "Usage: $0 <path_to_clone>"
    exit 1
fi

if [ -d "$1" ]; then
    echo "SDL already cloned in $1."
    exit 0
fi

echo "Cloning SDL..."
if [ "$GIT_SHALLOW" = true ]; then
    git clone --branch "$GIT_TAG" --depth 1 "$GIT_REPOSITORY" "$1"
else
    git clone --branch "$GIT_TAG" "$GIT_REPOSITORY" "$1"
fi

if [ $? -ne 0 ]; then
    echo "Failed to clone SDL."
    exit 1
fi

cd "$1" || { echo "Failed to enter cloned directory."; exit 1; }

mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR" || { echo "Failed to enter build directory."; exit 1; }

if [[ "$OSTYPE" == "darwin"* ]]; then
    echo "macOS detected. Configuring with macOS-specific flags..."
    cmake -DSDL_STATIC=ON -DBUILD_SHARED_LIBS=OFF \
          -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
          -DCMAKE_BUILD_TYPE=Release \
          -DCMAKE_INSTALL_PREFIX=../$INSTALL_DIR ..
elif [[ "$OSTYPE" == "linux-gnu"* ]]; then
    echo "Linux detected. Configuring with default flags..."
    cmake -DSDL_STATIC=ON -DBUILD_SHARED_LIBS=OFF \
          -DSDL_X11_XSCRNSAVER=OFF \
          -DSDL_X11_XTEST=OFF \
          -DCMAKE_BUILD_TYPE=Release \
          -DCMAKE_INSTALL_PREFIX=../$INSTALL_DIR ..
else
    echo "Unsupported OS type: $OSTYPE"
fi

if [ $? -ne 0 ]; then
    echo "Failed to configure SDL build."
    exit 1
fi

echo "Building Release..."
cmake --build . --config Release
if [ $? -ne 0 ]; then
    echo "Failed to build Release."
    exit 1
fi

echo "Installing Release..."
cmake --install . --config Release

echo "Configuring Debug build..."
cmake -DSDL_STATIC=ON -DBUILD_SHARED_LIBS=OFF \
      -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_INSTALL_PREFIX=../$INSTALL_DIR ..
if [ $? -ne 0 ]; then
    echo "Failed to configure Debug build."
    exit 1
fi

echo "Building Debug..."
cmake --build . --config Debug
if [ $? -ne 0 ]; then
    echo "Failed to build Debug."
    exit 1
fi

echo "Installing Debug..."
cmake --install . --config Debug

echo "Done."
exit 0
