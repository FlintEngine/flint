@echo off
setlocal

set "os=%OS%"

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
cd /d "%~dp0"
set "ENGINE_DIR=../"
call setup-sdl.bat "%ENGINE_DIR%/vendor/sdl"
call setup-sdl_ttf.bat "%ENGINE_DIR%/vendor/sdl_ttf"
call setup-sdl_image.bat "%ENGINE_DIR%/vendor/sdl_image"
call setup-sdl_mixer.bat "%ENGINE_DIR%/vendor/sdl_mixer"
call setup-spdlog.bat "%ENGINE_DIR%/vendor/spdlog"

pause