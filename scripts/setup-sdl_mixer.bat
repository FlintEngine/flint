:: SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
::
:: SPDX-License-Identifier: MIT

@echo off
setlocal

set "GIT_REPOSITORY=https://github.com/libsdl-org/SDL_mixer.git"
set "GIT_TAG=release-3.2.4"
set "SDL_MIXER_DIR=%~1"
set "BUILD_DIR=build"
set "INSTALL_DIR=install"
set "SDL_INSTALL_PREFIX=..\sdl\install"

if not exist "%~1" (
    echo Cloning SDL_mixer into %~1...
    git clone --branch %GIT_TAG% --depth 1 "%GIT_REPOSITORY%" "%~1"
) else (
    echo SDL_mixer already cloned in %~1.
    exit /b 1
)


cd /d "%SDL_MIXER_DIR%"
if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
cd "%BUILD_DIR%"

echo Configuring SDL_mixer Debug build...
cmake -DBUILD_SHARED_LIBS=ON -DSDLMIXER_VENDORED=OFF -DCMAKE_PREFIX_PATH=%SDL_INSTALL_PREFIX% -DCMAKE_BUILD_TYPE=Debug -DCMAKE_INSTALL_PREFIX=../%INSTALL_DIR% ..

if errorlevel 1 exit /b 1

echo Building SDL_mixer Debug...
cmake --build . --config Debug
if errorlevel 1 exit /b 1

echo Installing SDL_mixer Debug...
cmake --install . --config Debug
if errorlevel 1 exit /b 1

echo Configuring SDL_mixer Release build...
cmake -DBUILD_SHARED_LIBS=OFF -DSDLMIXER_VENDORED=OFF -DCMAKE_PREFIX_PATH=%SDL_INSTALL_PREFIX% -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=../%INSTALL_DIR% ..


echo Building SDL_mixer Release...
cmake --build . --config Release
if errorlevel 1 exit /b 1

echo Installing SDL_mixer Release...
cmake --install . --config Release
if errorlevel 1 exit /b 1

endlocal
