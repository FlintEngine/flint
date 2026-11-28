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

set "CONFIG=All"
set "FORCE_FLAG="

:parse_args
if "%~1"=="" goto :args_done
if /I "%~1"=="--force" (
    set "FORCE_FLAG=--force"
) else if /I "%~1"=="-f" (
    set "FORCE_FLAG=--force"
) else if /I "%~1"=="Debug" (
    set "CONFIG=Debug"
) else if /I "%~1"=="Release" (
    set "CONFIG=Release"
) else if /I "%~1"=="All" (
    set "CONFIG=All"
) else (
    echo Usage: %~nx0 [Debug^|Release^|All] [--force]
    exit /b 1
)
shift /1
goto :parse_args

:args_done
set "SCRIPT_DIR=%~dp0"
set "VENDOR_DIR=%SCRIPT_DIR%..\vendor"

call "%SCRIPT_DIR%setup-sdl.bat" "%VENDOR_DIR%\sdl" "%CONFIG%" %FORCE_FLAG%
if errorlevel 1 exit /b 1

call "%SCRIPT_DIR%setup-sdl_ttf.bat" "%VENDOR_DIR%\sdl_ttf" "%CONFIG%" %FORCE_FLAG%
if errorlevel 1 exit /b 1

call "%SCRIPT_DIR%setup-sdl_image.bat" "%VENDOR_DIR%\sdl_image" "%CONFIG%" %FORCE_FLAG%
if errorlevel 1 exit /b 1

call "%SCRIPT_DIR%setup-sdl_mixer.bat" "%VENDOR_DIR%\sdl_mixer" "%CONFIG%" %FORCE_FLAG%
if errorlevel 1 exit /b 1

call "%SCRIPT_DIR%setup-spdlog.bat" "%VENDOR_DIR%\spdlog" "%CONFIG%" %FORCE_FLAG%
if errorlevel 1 exit /b 1

endlocal
exit /b 0
