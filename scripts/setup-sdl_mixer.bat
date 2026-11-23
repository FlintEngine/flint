:: SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
::
:: SPDX-License-Identifier: MIT

@echo off
setlocal

set "GIT_REPOSITORY=https://github.com/libsdl-org/SDL_mixer.git"
set "GIT_TAG=release-3.2.4"
set "SDL_MIXER_DIR=%~1"

if "%SDL_MIXER_DIR%"=="" (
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
for %%I in ("%SDL_MIXER_DIR%\..\sdl\install") do (
    set "SDL_INSTALL_PREFIX=%%~fI"
)

if not exist "%SDL_INSTALL_PREFIX%" (
    echo SDL3 install directory not found at %SDL_INSTALL_PREFIX%. Build SDL3 first.
    exit /b 1
)

if not exist "%SDL_MIXER_DIR%" (
    echo Cloning SDL_mixer into %SDL_MIXER_DIR%...
    git clone --branch "%GIT_TAG%" --depth 1 "%GIT_REPOSITORY%" "%SDL_MIXER_DIR%"
    if errorlevel 1 exit /b 1
) else (
    echo SDL_mixer already cloned in %SDL_MIXER_DIR%.
)

set "BUILD_DIR=%SDL_MIXER_DIR%\build"
set "INSTALL_DIR=%SDL_MIXER_DIR%\install"

if "%FORCE%"=="1" (
    echo Force rebuild enabled for SDL_mixer ^(%CONFIG%^)...
    if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
    if /I "%CONFIG%"=="All" (
        if exist "%INSTALL_DIR%" rmdir /s /q "%INSTALL_DIR%"
    ) else if /I "%CONFIG%"=="Debug" (
        if exist "%INSTALL_DIR%\.built-debug" del /q "%INSTALL_DIR%\.built-debug"
    ) else if /I "%CONFIG%"=="Release" (
        if exist "%INSTALL_DIR%\.built-release" del /q "%INSTALL_DIR%\.built-release"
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
if exist "%INSTALL_DIR%\.built-debug" (
    echo SDL_mixer Debug already built. Skipping ^(use --force to rebuild^).
    exit /b 0
)

echo Configuring SDL_mixer Debug...
cmake -S "%SDL_MIXER_DIR%" -B "%BUILD_DIR%" ^
    -DBUILD_SHARED_LIBS=ON ^
    -DSDLMIXER_VENDORED=OFF ^
    -DSDLMIXER_TESTS=OFF ^
    -DSDLMIXER_EXAMPLES=OFF ^
    -DCMAKE_PREFIX_PATH="%SDL_INSTALL_PREFIX%" ^
    -DCMAKE_BUILD_TYPE=Debug ^
    -DCMAKE_INSTALL_PREFIX="%INSTALL_DIR%"
if errorlevel 1 exit /b 1

echo Building SDL_mixer Debug...
cmake --build "%BUILD_DIR%" --config Debug --parallel
if errorlevel 1 exit /b 1

echo Installing SDL_mixer Debug...
cmake --install "%BUILD_DIR%" --config Debug
if errorlevel 1 exit /b 1

type nul > "%INSTALL_DIR%\.built-debug"
exit /b 0

:build_release
if exist "%INSTALL_DIR%\.built-release" (
    echo SDL_mixer Release already built. Skipping ^(use --force to rebuild^).
    exit /b 0
)

echo Configuring SDL_mixer Release...
cmake -S "%SDL_MIXER_DIR%" -B "%BUILD_DIR%" ^
    -DBUILD_SHARED_LIBS=OFF ^
    -DSDLMIXER_VENDORED=OFF ^
    -DSDLMIXER_TESTS=OFF ^
    -DSDLMIXER_EXAMPLES=OFF ^
    -DCMAKE_PREFIX_PATH="%SDL_INSTALL_PREFIX%" ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_INSTALL_PREFIX="%INSTALL_DIR%"
if errorlevel 1 exit /b 1

echo Building SDL_mixer Release...
cmake --build "%BUILD_DIR%" --config Release --parallel
if errorlevel 1 exit /b 1

echo Installing SDL_mixer Release...
cmake --install "%BUILD_DIR%" --config Release
if errorlevel 1 exit /b 1

type nul > "%INSTALL_DIR%\.built-release"
exit /b 0
