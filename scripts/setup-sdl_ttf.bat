:: SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
::
:: SPDX-License-Identifier: MIT

@echo off
setlocal

set "GIT_REPOSITORY=https://github.com/libsdl-org/SDL_ttf.git"
set "GIT_TAG=release-3.2.2"
set "SDL_TTF_DIR=%~1"
set "BUILD_DIR=build"
set "INSTALL_DIR=install"
set "SDL_INSTALL_PREFIX=..\sdl\install"

:: Clone if directory doesn't exist
if not exist "%SDL_TTF_DIR%" (
    echo Cloning SDL_ttf into %SDL_TTF_DIR%...
    git clone --recurse-submodules -j4 --branch %GIT_TAG% "%GIT_REPOSITORY%" "%SDL_TTF_DIR%"
) else (
    echo SDL ttf already cloned in %~1
    exit /b 1
)

:: Configure the project (only once)
cd /d "%SDL_TTF_DIR%"
if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
cd "%BUILD_DIR%"

echo Configuring SDL_ttf Debug build...
cmake -DBUILD_SHARED_LIBS=ON -DCMAKE_PREFIX_PATH=%SDL_INSTALL_PREFIX% -DCMAKE_BUILD_TYPE=Debug -DCMAKE_INSTALL_PREFIX=../%INSTALL_DIR% ..

if errorlevel 1 exit /b 1

:: Build and install Debug
echo Building SDL_ttf Debug...
cmake --build . --config Debug
if errorlevel 1 exit /b 1

echo Installing SDL_ttf Debug...
cmake --install . --config Debug
if errorlevel 1 exit /b 1


:: Build and install Release
echo Configuring SDL_ttf Release build...
cmake -DBUILD_SHARED_LIBS=OFF -DCMAKE_PREFIX_PATH=%SDL_INSTALL_PREFIX% -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=../%INSTALL_DIR% ..

echo Building SDL_ttf Release...
cmake --build . --config Release
if errorlevel 1 exit /b 1

echo Installing SDL_ttf Release...
cmake --install . --config Release
if errorlevel 1 exit /b 1

endlocal
