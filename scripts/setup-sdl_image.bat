:: SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
::
:: SPDX-License-Identifier: MIT

@echo off
setlocal

set "GIT_REPOSITORY=https://github.com/libsdl-org/SDL_image.git"
set "GIT_TAG=release-3.4.4"
set "SDL_IMAGE_DIR=%~1"
set "CONFIG=%~2"

if "%SDL_IMAGE_DIR%"=="" (
    echo Usage: %~nx0 ^<path_to_clone^> [Debug^|Release^|All]
    exit /b 1
)

if "%CONFIG%"=="" set "CONFIG=All"

if /I not "%CONFIG%"=="Debug" if /I not "%CONFIG%"=="Release" if /I not "%CONFIG%"=="All" (
    echo Usage: %~nx0 ^<path_to_clone^> [Debug^|Release^|All]
    exit /b 1
)

for %%I in ("%SDL_IMAGE_DIR%\..\sdl\install") do (
    set "SDL_INSTALL_PREFIX=%%~fI"
)

if not exist "%SDL_IMAGE_DIR%" (
    echo Cloning SDL_image into %SDL_IMAGE_DIR%...
    git clone --recurse-submodules --shallow-submodules --depth 1 -j9 --branch "%GIT_TAG%" "%GIT_REPOSITORY%" "%SDL_IMAGE_DIR%"
    if errorlevel 1 exit /b 1
) else (
    echo SDL_image already cloned in %SDL_IMAGE_DIR%.
)

set "BUILD_DIR=%SDL_IMAGE_DIR%\build"
set "INSTALL_DIR=%SDL_IMAGE_DIR%\install"

if /I "%CONFIG%"=="Debug" (
    call :build_debug
    if errorlevel 1 exit /b 1
    exit /b 0
)

if /I "%CONFIG%"=="Release" (
    call :build_release
    if errorlevel 1 exit /b 1
    exit /b 0
)

call :build_debug
if errorlevel 1 exit /b 1

call :build_release
if errorlevel 1 exit /b 1

exit /b 0

:build_debug
echo Configuring SDL_image Debug...
cmake -S "%SDL_IMAGE_DIR%" -B "%BUILD_DIR%" ^
    -DBUILD_SHARED_LIBS=ON ^
    -DSDLIMAGE_AVIF=OFF ^
    -DSDLIMAGE_SAMPLES=OFF ^
    -DSDLIMAGE_TESTS=OFF ^
    -DCMAKE_PREFIX_PATH="%SDL_INSTALL_PREFIX%" ^
    -DCMAKE_BUILD_TYPE=Debug ^
    -DCMAKE_INSTALL_PREFIX="%INSTALL_DIR%"
if errorlevel 1 exit /b 1

echo Building SDL_image Debug...
cmake --build "%BUILD_DIR%" --config Debug --parallel
if errorlevel 1 exit /b 1

echo Installing SDL_image Debug...
cmake --install "%BUILD_DIR%" --config Debug
if errorlevel 1 exit /b 1

exit /b 0

:build_release
echo Configuring SDL_image Release...
cmake -S "%SDL_IMAGE_DIR%" -B "%BUILD_DIR%" ^
    -DBUILD_SHARED_LIBS=OFF ^
    -DSDLIMAGE_AVIF=OFF ^
    -DSDLIMAGE_SAMPLES=OFF ^
    -DSDLIMAGE_TESTS=OFF ^
    -DCMAKE_PREFIX_PATH="%SDL_INSTALL_PREFIX%" ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_INSTALL_PREFIX="%INSTALL_DIR%"
if errorlevel 1 exit /b 1

echo Building SDL_image Release...
cmake --build "%BUILD_DIR%" --config Release --parallel
if errorlevel 1 exit /b 1

echo Installing SDL_image Release...
cmake --install "%BUILD_DIR%" --config Release
if errorlevel 1 exit /b 1

exit /b 0
