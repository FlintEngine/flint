:: SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
::
:: SPDX-License-Identifier: MIT

@echo off
setlocal

set "GIT_REPOSITORY=https://github.com/gabime/spdlog.git"
set "GIT_TAG=v1.17.0"
set "SPDLOG_DIR=%~1"
set "CONFIG=%~2"

if "%SPDLOG_DIR%"=="" (
    echo Usage: %~nx0 ^<path_to_clone^> [Debug^|Release^|All]
    exit /b 1
)

if "%CONFIG%"=="" set "CONFIG=All"

if /I not "%CONFIG%"=="Debug" if /I not "%CONFIG%"=="Release" if /I not "%CONFIG%"=="All" (
    echo Usage: %~nx0 ^<path_to_clone^> [Debug^|Release^|All]
    exit /b 1
)

if not exist "%SPDLOG_DIR%" (
    echo Cloning spdlog into %SPDLOG_DIR%...
    git clone --branch "%GIT_TAG%" --depth 1 "%GIT_REPOSITORY%" "%SPDLOG_DIR%"
    if errorlevel 1 exit /b 1
) else (
    echo spdlog already cloned in %SPDLOG_DIR%.
)

set "BUILD_DIR=%SPDLOG_DIR%\build"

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
echo Configuring spdlog Debug...
cmake -S "%SPDLOG_DIR%" -B "%BUILD_DIR%" ^
    -DCMAKE_BUILD_TYPE=Debug ^
    -DSPDLOG_BUILD_EXAMPLE=OFF ^
    -DSPDLOG_BUILD_EXAMPLE_HO=OFF ^
    -DSPDLOG_BUILD_TESTS=OFF ^
    -DSPDLOG_BUILD_TESTS_HO=OFF ^
    -DSPDLOG_BUILD_BENCH=OFF
if errorlevel 1 exit /b 1

echo Building spdlog Debug...
cmake --build "%BUILD_DIR%" --config Debug --parallel
if errorlevel 1 exit /b 1

exit /b 0

:build_release
echo Configuring spdlog Release...
cmake -S "%SPDLOG_DIR%" -B "%BUILD_DIR%" ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DSPDLOG_BUILD_EXAMPLE=OFF ^
    -DSPDLOG_BUILD_EXAMPLE_HO=OFF ^
    -DSPDLOG_BUILD_TESTS=OFF ^
    -DSPDLOG_BUILD_TESTS_HO=OFF ^
    -DSPDLOG_BUILD_BENCH=OFF
if errorlevel 1 exit /b 1

echo Building spdlog Release...
cmake --build "%BUILD_DIR%" --config Release --parallel
if errorlevel 1 exit /b 1

exit /b 0
