:: SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
::
:: SPDX-License-Identifier: MIT

@echo off
setlocal DisableDelayedExpansion

set "GIT_REPOSITORY=https://github.com/libsdl-org/SDL.git"
set "GIT_TAG=release-3.4.12"
set "SDL_DIR=%~1"

if "%SDL_DIR%"=="" (
    echo Usage: %~nx0 ^<path_to_clone^> [Debug^|Release^|All] [--force]
    exit /b 1
)
shift /1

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
shift /1
goto :parse_args

:args_done
if not exist "%SDL_DIR%" (
    echo Cloning SDL into "%SDL_DIR%"...
    git clone --branch "%GIT_TAG%" --depth 1 "%GIT_REPOSITORY%" "%SDL_DIR%"
    if errorlevel 1 exit /b 1
) else (
    echo SDL already cloned in "%SDL_DIR%".
)


if not exist "%SDL_DIR%\.git" (
    echo Error: "%SDL_DIR%" is not a Git checkout.
    exit /b 1
)
set "TAG_MATCH="
for /f "delims=" %%T in ('git -C "%SDL_DIR%" tag --points-at HEAD --list "%GIT_TAG%"') do (
    if "%%T"=="%GIT_TAG%" set "TAG_MATCH=1"
)
if not defined TAG_MATCH (
    echo Error: SDL3 checkout does not match %GIT_TAG%.
    echo Fetch and check out the required tag, then run setup again.
    exit /b 1
)

set "BUILD_DIR=%SDL_DIR%\build"
set "INSTALL_DIR=%SDL_DIR%\install"

set "CLEAN_FIRST="
if "%FORCE%"=="1" (
    echo Force rebuild enabled for SDL3 ^(%CONFIG%^)...
    set "CLEAN_FIRST=--clean-first"
    if /I "%CONFIG%"=="All" (
        if exist "%INSTALL_DIR%" rmdir /s /q "%INSTALL_DIR%"
        if exist "%INSTALL_DIR%" exit /b 1
        if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
        if exist "%BUILD_DIR%" exit /b 1
    ) else if /I "%CONFIG%"=="Debug" (
        if exist "%INSTALL_DIR%\.built-debug" del /q "%INSTALL_DIR%\.built-debug"
        if exist "%INSTALL_DIR%\.built-debug" exit /b 1
    ) else if /I "%CONFIG%"=="Release" (
        if exist "%INSTALL_DIR%\.built-release" del /q "%INSTALL_DIR%\.built-release"
        if exist "%INSTALL_DIR%\.built-release" exit /b 1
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
if exist "%INSTALL_DIR%\.built-debug" ^
if exist "%BUILD_DIR%\Debug\SDL3.lib" ^
if exist "%BUILD_DIR%\Debug\SDL3.dll" ^
if exist "%INSTALL_DIR%\cmake\SDL3Config.cmake" ^
if exist "%INSTALL_DIR%\cmake\SDL3sharedTargets.cmake" ^
if exist "%INSTALL_DIR%\cmake\SDL3sharedTargets-debug.cmake" (
    findstr /x /l /c:"%GIT_TAG%" "%INSTALL_DIR%\.built-debug" >nul
    if not errorlevel 1 (
        echo SDL3 Debug already built for %GIT_TAG%. Skipping ^(use --force to rebuild^).
        exit /b 0
    )
)

if exist "%INSTALL_DIR%\.built-debug" del /q "%INSTALL_DIR%\.built-debug"
if exist "%INSTALL_DIR%\.built-debug" exit /b 1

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
cmake --build "%BUILD_DIR%" --config Debug --parallel %CLEAN_FIRST%
if errorlevel 1 exit /b 1

echo Installing SDL3 Debug...
cmake --install "%BUILD_DIR%" --config Debug
if errorlevel 1 exit /b 1

if not exist "%BUILD_DIR%\Debug\SDL3.lib" (
    echo Error: Expected SDL3 Debug build artifact missing: "%BUILD_DIR%\Debug\SDL3.lib"
    exit /b 1
)
if not exist "%BUILD_DIR%\Debug\SDL3.dll" (
    echo Error: Expected SDL3 Debug build artifact missing: "%BUILD_DIR%\Debug\SDL3.dll"
    exit /b 1
)
>"%INSTALL_DIR%\.built-debug" echo(%GIT_TAG%
if errorlevel 1 exit /b 1
exit /b 0

:build_release
if exist "%INSTALL_DIR%\.built-release" ^
if exist "%BUILD_DIR%\Release\SDL3-static.lib" ^
if exist "%INSTALL_DIR%\cmake\SDL3Config.cmake" ^
if exist "%INSTALL_DIR%\cmake\SDL3staticTargets.cmake" ^
if exist "%INSTALL_DIR%\cmake\SDL3staticTargets-release.cmake" (
    findstr /x /l /c:"%GIT_TAG%" "%INSTALL_DIR%\.built-release" >nul
    if not errorlevel 1 (
        echo SDL3 Release already built for %GIT_TAG%. Skipping ^(use --force to rebuild^).
        exit /b 0
    )
)

if exist "%INSTALL_DIR%\.built-release" del /q "%INSTALL_DIR%\.built-release"
if exist "%INSTALL_DIR%\.built-release" exit /b 1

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
cmake --build "%BUILD_DIR%" --config Release --parallel %CLEAN_FIRST%
if errorlevel 1 exit /b 1

echo Installing SDL3 Release...
cmake --install "%BUILD_DIR%" --config Release
if errorlevel 1 exit /b 1

if not exist "%BUILD_DIR%\Release\SDL3-static.lib" (
    echo Error: Expected SDL3 Release build artifact missing: "%BUILD_DIR%\Release\SDL3-static.lib"
    exit /b 1
)
>"%INSTALL_DIR%\.built-release" echo(%GIT_TAG%
if errorlevel 1 exit /b 1
exit /b 0
