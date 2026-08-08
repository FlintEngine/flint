:: SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
::
:: SPDX-License-Identifier: MIT

@echo off
setlocal

set "GIT_REPOSITORY=https://github.com/libsdl-org/SDL.git"
set "GIT_TAG=release-3.4.12"
set "BUILD_DIR=build"
set "INSTALL_DIR=install"

if not exist "%~1" (
    echo Cloning SDL into %~1...
    git clone --branch %GIT_TAG% --depth 1 "%GIT_REPOSITORY%" "%~1"
) else (
    echo SDL already cloned in %~1.
    exit /b 1
)

cd /d "%~1"
if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
cd "%BUILD_DIR%"

echo Configuring SDL3 Debug...
cmake -DSDL_STATIC=ON -DBUILD_SHARED_LIB=OFF -DCMAKE_BUILD_TYPE=Debug -DCMAKE_INSTALL_PREFIX=../%INSTALL_DIR% ..
if errorlevel 1 exit /b 1

echo Building SDL3 Debug...
cmake --build . --config Debug
if errorlevel 1 exit /b 1

echo Installing SDL3 Debug...
cmake --install . --config Debug


echo Configuring SDL3 Release...
cmake -DSDL_STATIC=ON -DBUILD_SHARED_LIB=OFF -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=../%INSTALL_DIR% ..
if errorlevel 1 exit /b 1

echo Building SDL3 Release...
cmake --build . --config Release
if errorlevel 1 exit /b 1

echo Installing SDL3 Release...
cmake --install . --config Release
if errorlevel 1 exit /b 1

endlocal
