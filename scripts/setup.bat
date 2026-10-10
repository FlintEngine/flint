:: SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
::
:: SPDX-License-Identifier: MIT

@echo off
setlocal

where git >nul 2>&1
if errorlevel 1 (
    echo Git is not installed or not in PATH.
    exit /b 1
)

where cmake >nul 2>&1
if errorlevel 1 (
    echo CMake is not installed or not in PATH.
    exit /b 1
)

set "CONFIG=%~1"
if "%CONFIG%"=="" set "CONFIG=All"

if /I not "%CONFIG%"=="Debug" if /I not "%CONFIG%"=="Release" if /I not "%CONFIG%"=="All" (
    echo Usage: %~nx0 [Debug^|Release^|All]
    exit /b 1
)

set "SCRIPT_DIR=%~dp0"
set "VENDOR_DIR=%SCRIPT_DIR%..\vendor"

call "%SCRIPT_DIR%setup-sdl.bat" "%VENDOR_DIR%\sdl" "%CONFIG%"
if errorlevel 1 exit /b 1

call "%SCRIPT_DIR%setup-sdl_ttf.bat" "%VENDOR_DIR%\sdl_ttf" "%CONFIG%"
if errorlevel 1 exit /b 1

call "%SCRIPT_DIR%setup-sdl_image.bat" "%VENDOR_DIR%\sdl_image" "%CONFIG%"
if errorlevel 1 exit /b 1

call "%SCRIPT_DIR%setup-sdl_mixer.bat" "%VENDOR_DIR%\sdl_mixer" "%CONFIG%"
if errorlevel 1 exit /b 1

call "%SCRIPT_DIR%setup-spdlog.bat" "%VENDOR_DIR%\spdlog" "%CONFIG%"
if errorlevel 1 exit /b 1

endlocal
exit /b 0
