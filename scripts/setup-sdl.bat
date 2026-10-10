:: SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
::
:: SPDX-License-Identifier: MIT

@echo off
setlocal

set "GIT_REPOSITORY=https://github.com/libsdl-org/SDL.git"
set "GIT_TAG=release-3.4.12"
set "SDL_DIR=%~1"
set "CONFIG=%~2"

if "%SDL_DIR%"=="" (
    echo Usage: %~nx0 ^<path_to_clone^> [Debug^|Release^|All]
    exit /b 1
)

if "%CONFIG%"=="" set "CONFIG=All"

if /I not "%CONFIG%"=="Debug" if /I not "%CONFIG%"=="Release" if /I not "%CONFIG%"=="All" (
    echo Usage: %~nx0 ^<path_to_clone^> [Debug^|Release^|All]
    exit /b 1
)

if not exist "%SDL_DIR%" (
    echo Cloning SDL into %SDL_DIR%...
    git clone --branch "%GIT_TAG%" --depth 1 "%GIT_REPOSITORY%" "%SDL_DIR%"
    if errorlevel 1 exit /b 1
) else (
    echo SDL already cloned in %SDL_DIR%.
)

set "BUILD_DIR=%SDL_DIR%\build"
set "INSTALL_DIR=%SDL_DIR%\install"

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
echo Configuring SDL3 Debug...
cmake -S "%SDL_DIR%" -B "%BUILD_DIR%" ^
    -DSDL_STATIC=OFF ^
    -DSDL_SHARED=ON ^
    -DSDL_TEST_LIBRARY=OFF ^
    -DSDL_TESTS=OFF ^
    -DSDL_EXAMPLES=OFF ^
    -DCMAKE_BUILD_TYPE=Debug ^
    -DCMAKE_INSTALL_PREFIX="%INSTALL_DIR%"
if errorlevel 1 exit /b 1

echo Building SDL3 Debug...
cmake --build "%BUILD_DIR%" --config Debug --parallel
if errorlevel 1 exit /b 1

echo Installing SDL3 Debug...
cmake --install "%BUILD_DIR%" --config Debug
if errorlevel 1 exit /b 1

exit /b 0

:build_release
echo Configuring SDL3 Release...
cmake -S "%SDL_DIR%" -B "%BUILD_DIR%" ^
    -DSDL_STATIC=ON ^
    -DSDL_SHARED=OFF ^
    -DSDL_TEST_LIBRARY=OFF ^
    -DSDL_TESTS=OFF ^
    -DSDL_EXAMPLES=OFF ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_INSTALL_PREFIX="%INSTALL_DIR%"
if errorlevel 1 exit /b 1

echo Building SDL3 Release...
cmake --build "%BUILD_DIR%" --config Release --parallel
if errorlevel 1 exit /b 1

echo Installing SDL3 Release...
cmake --install "%BUILD_DIR%" --config Release
if errorlevel 1 exit /b 1

exit /b 0
