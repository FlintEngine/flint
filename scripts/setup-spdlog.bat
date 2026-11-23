:: SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
::
:: SPDX-License-Identifier: MIT

@echo off
setlocal

set "GIT_REPOSITORY=https://github.com/gabime/spdlog.git"
set "GIT_TAG=v1.17.0"
set "SPDLOG_DIR=%~1"

if "%SPDLOG_DIR%"=="" (
    echo Usage: %~nx0 ^<path_to_clone^> [Debug^|Release^|All] [--force]
    exit /b 1
)
shift

set "CONFIG=All"
set "FORCE=0"

:parse_args
if "%~1"=="" goto :args_done
if /I "%~1"=="--force" (
    set "FORCE=1"
) else if /I "%~1"=="-f" (
    set "FORCE=1"
) else if /I "%~1"=="Debug" (
    set "CONFIG=Debug"
) else if /I "%~1"=="Release" (
    set "CONFIG=Release"
) else if /I "%~1"=="All" (
    set "CONFIG=All"
) else (
    echo Usage: %~nx0 ^<path_to_clone^> [Debug^|Release^|All] [--force]
    exit /b 1
)
shift
goto :parse_args

:args_done
if not exist "%SPDLOG_DIR%" (
    echo Cloning spdlog into %SPDLOG_DIR%...
    git clone --branch "%GIT_TAG%" --depth 1 "%GIT_REPOSITORY%" "%SPDLOG_DIR%"
    if errorlevel 1 exit /b 1
) else (
    echo spdlog already cloned in %SPDLOG_DIR%.
)

set "BUILD_DIR=%SPDLOG_DIR%\build"

if "%FORCE%"=="1" (
    echo Force rebuild enabled for spdlog ^(%CONFIG%^)...
    if /I "%CONFIG%"=="All" (
        if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
    ) else if /I "%CONFIG%"=="Debug" (
        if exist "%BUILD_DIR%\CMakeCache.txt" del /q "%BUILD_DIR%\CMakeCache.txt"
        if exist "%BUILD_DIR%\CMakeFiles" rmdir /s /q "%BUILD_DIR%\CMakeFiles"
        if exist "%BUILD_DIR%\.built-debug" del /q "%BUILD_DIR%\.built-debug"
    ) else if /I "%CONFIG%"=="Release" (
        if exist "%BUILD_DIR%\CMakeCache.txt" del /q "%BUILD_DIR%\CMakeCache.txt"
        if exist "%BUILD_DIR%\CMakeFiles" rmdir /s /q "%BUILD_DIR%\CMakeFiles"
        if exist "%BUILD_DIR%\.built-release" del /q "%BUILD_DIR%\.built-release"
    )
)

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
if exist "%BUILD_DIR%\.built-debug" (
    echo spdlog Debug already built. Skipping ^(use --force to rebuild^).
    exit /b 0
)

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

type nul > "%BUILD_DIR%\.built-debug"
exit /b 0

:build_release
if exist "%BUILD_DIR%\.built-release" (
    echo spdlog Release already built. Skipping ^(use --force to rebuild^).
    exit /b 0
)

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

type nul > "%BUILD_DIR%\.built-release"
exit /b 0
