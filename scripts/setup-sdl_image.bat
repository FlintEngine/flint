:: SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
::
:: SPDX-License-Identifier: MIT

@echo off
setlocal

set "GIT_REPOSITORY=https://github.com/libsdl-org/SDL_image.git"
set "GIT_TAG=release-3.4.4"
set "SDL_IMAGE_DIR=%~1"
set "BUILD_DIR=build"
set "INSTALL_DIR=install"
set "SDL_INSTALL_PREFIX=..\sdl\install"

if not exist "%SDL_IMAGE_DIR%" (
    echo Cloning SDL_image into %SDL_IMAGE_DIR%...
    git clone --recurse-submodules -j9 --branch %GIT_TAG% "%GIT_REPOSITORY%" "%SDL_IMAGE_DIR%"
) else (
    echo SDL Image already cloned in %~1
    exit /b 1
)

:: One CMake configure step
cd /d "%SDL_IMAGE_DIR%"
if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
cd "%BUILD_DIR%"

cmake -DBUILD_SHARED_LIBS=ON -DCMAKE_PREFIX_PATH=%SDL_INSTALL_PREFIX% -DSDLIMAGE_AVIF=OFF -DCMAKE_BUILD_TYPE=Debug -DCMAKE_INSTALL_PREFIX=../%INSTALL_DIR% ..

:: Build both Debug and Release
cmake --build . --config Debug
cmake --install . --config Debug


cmake -DBUILD_SHARED_LIBS=OFF -DCMAKE_PREFIX_PATH=%SDL_INSTALL_PREFIX% -DSDLIMAGE_AVIF=OFF -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=../%INSTALL_DIR% ..
cmake --build . --config Release
cmake --install . --config Release

endlocal
