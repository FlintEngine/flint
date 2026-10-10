:: SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
::
:: SPDX-License-Identifier: MIT

@echo off
setlocal

set "GIT_REPOSITORY=https://github.com/libsdl-org/SDL_ttf.git"
set "GIT_TAG=release-3.2.2"
set "SDL_TTF_DIR=%~1"
set "CONFIG=%~2"

if "%SDL_TTF_DIR%"=="" (
    echo Usage: %~nx0 ^<path_to_clone^> [Debug^|Release^|All]
    exit /b 1
)

if "%CONFIG%"=="" set "CONFIG=All"

if /I not "%CONFIG%"=="Debug" if /I not "%CONFIG%"=="Release" if /I not "%CONFIG%"=="All" (
    echo Usage: %~nx0 ^<path_to_clone^> [Debug^|Release^|All]
    exit /b 1
)

for %%I in ("%SDL_TTF_DIR%\..\sdl\install") do (
    set "SDL_INSTALL_PREFIX=%%~fI"
)

if not exist "%SDL_TTF_DIR%" (
    echo Cloning SDL_ttf into %SDL_TTF_DIR%...
    git clone --recurse-submodules --shallow-submodules --depth 1 -j4 --branch "%GIT_TAG%" "%GIT_REPOSITORY%" "%SDL_TTF_DIR%"
    if errorlevel 1 exit /b 1
) else (
    echo SDL_ttf already cloned in %SDL_TTF_DIR%.
)

set "BUILD_DIR=%SDL_TTF_DIR%\build"
set "INSTALL_DIR=%SDL_TTF_DIR%\install"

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
echo Configuring SDL_ttf Debug...
cmake -S "%SDL_TTF_DIR%" -B "%BUILD_DIR%" ^
    -DBUILD_SHARED_LIBS=ON ^
    -DSDLTTF_SAMPLES=OFF ^
    -DCMAKE_PREFIX_PATH="%SDL_INSTALL_PREFIX%" ^
    -DCMAKE_BUILD_TYPE=Debug ^
    -DCMAKE_INSTALL_PREFIX="%INSTALL_DIR%"
if errorlevel 1 exit /b 1

echo Building SDL_ttf Debug...
cmake --build "%BUILD_DIR%" --config Debug --parallel
if errorlevel 1 exit /b 1

echo Installing SDL_ttf Debug...
cmake --install "%BUILD_DIR%" --config Debug
if errorlevel 1 exit /b 1

exit /b 0

:build_release
echo Configuring SDL_ttf Release...
cmake -S "%SDL_TTF_DIR%" -B "%BUILD_DIR%" ^
    -DBUILD_SHARED_LIBS=OFF ^
    -DSDLTTF_SAMPLES=OFF ^
    -DCMAKE_PREFIX_PATH="%SDL_INSTALL_PREFIX%" ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_INSTALL_PREFIX="%INSTALL_DIR%"
if errorlevel 1 exit /b 1

echo Building SDL_ttf Release...
cmake --build "%BUILD_DIR%" --config Release --parallel
if errorlevel 1 exit /b 1

echo Installing SDL_ttf Release...
cmake --install "%BUILD_DIR%" --config Release
if errorlevel 1 exit /b 1

exit /b 0
