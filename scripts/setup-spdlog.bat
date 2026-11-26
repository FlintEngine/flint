:: SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
::
:: SPDX-License-Identifier: MIT

@echo off
setlocal DisableDelayedExpansion

set "GIT_REPOSITORY=https://github.com/gabime/spdlog.git"
set "GIT_TAG=v1.17.0"
set "SPDLOG_DIR=%~1"

if "%SPDLOG_DIR%"=="" (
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
if not exist "%SPDLOG_DIR%" (
    echo Cloning spdlog into "%SPDLOG_DIR%"...
    git clone --branch "%GIT_TAG%" --depth 1 "%GIT_REPOSITORY%" "%SPDLOG_DIR%"
    if errorlevel 1 exit /b 1
) else (
    echo spdlog already cloned in "%SPDLOG_DIR%".
)

if not exist "%SPDLOG_DIR%\.git" (
    echo Error: "%SPDLOG_DIR%" is not a Git checkout.
    exit /b 1
)
set "TAG_MATCH="
for /f "delims=" %%T in ('git -C "%SPDLOG_DIR%" tag --points-at HEAD --list "%GIT_TAG%"') do (
    if "%%T"=="%GIT_TAG%" set "TAG_MATCH=1"
)
if not defined TAG_MATCH (
    echo Error: spdlog checkout does not match %GIT_TAG%.
    echo Fetch and check out the required tag, then run setup again.
    exit /b 1
)

set "BUILD_DIR=%SPDLOG_DIR%\build"

set "CLEAN_FIRST="
if "%FORCE%"=="1" (
    echo Force rebuild enabled for spdlog ^(%CONFIG%^)...
    set "CLEAN_FIRST=--clean-first"
    if /I "%CONFIG%"=="All" (
        if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
        if exist "%BUILD_DIR%" exit /b 1
    ) else if /I "%CONFIG%"=="Debug" (
        if exist "%BUILD_DIR%\.built-debug" del /q "%BUILD_DIR%\.built-debug"
        if exist "%BUILD_DIR%\.built-debug" exit /b 1
    ) else if /I "%CONFIG%"=="Release" (
        if exist "%BUILD_DIR%\.built-release" del /q "%BUILD_DIR%\.built-release"
        if exist "%BUILD_DIR%\.built-release" exit /b 1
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
if exist "%BUILD_DIR%\.built-debug" if exist "%BUILD_DIR%\Debug\spdlogd.lib" (
    findstr /x /l /c:"%GIT_TAG%" "%BUILD_DIR%\.built-debug" >nul
    if not errorlevel 1 (
        echo spdlog Debug already built for %GIT_TAG%. Skipping ^(use --force to rebuild^).
        exit /b 0
    )
)

if exist "%BUILD_DIR%\.built-debug" del /q "%BUILD_DIR%\.built-debug"
if exist "%BUILD_DIR%\.built-debug" exit /b 1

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
cmake --build "%BUILD_DIR%" --config Debug --parallel %CLEAN_FIRST%
if errorlevel 1 exit /b 1

if not exist "%BUILD_DIR%\Debug\spdlogd.lib" (
    echo Error: Expected spdlog Debug build artifact missing: "%BUILD_DIR%\Debug\spdlogd.lib"
    exit /b 1
)
>"%BUILD_DIR%\.built-debug" echo(%GIT_TAG%
if errorlevel 1 exit /b 1
exit /b 0

:build_release
if exist "%BUILD_DIR%\.built-release" if exist "%BUILD_DIR%\Release\spdlog.lib" (
    findstr /x /l /c:"%GIT_TAG%" "%BUILD_DIR%\.built-release" >nul
    if not errorlevel 1 (
        echo spdlog Release already built for %GIT_TAG%. Skipping ^(use --force to rebuild^).
        exit /b 0
    )
)

if exist "%BUILD_DIR%\.built-release" del /q "%BUILD_DIR%\.built-release"
if exist "%BUILD_DIR%\.built-release" exit /b 1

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
cmake --build "%BUILD_DIR%" --config Release --parallel %CLEAN_FIRST%
if errorlevel 1 exit /b 1

if not exist "%BUILD_DIR%\Release\spdlog.lib" (
    echo Error: Expected spdlog Release build artifact missing: "%BUILD_DIR%\Release\spdlog.lib"
    exit /b 1
)
>"%BUILD_DIR%\.built-release" echo(%GIT_TAG%
if errorlevel 1 exit /b 1
exit /b 0
