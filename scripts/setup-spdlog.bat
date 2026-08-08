:: SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
::
:: SPDX-License-Identifier: MIT

@echo off
setlocal

:: Variables
set "GIT_REPOSITORY=https://github.com/gabime/spdlog.git"
set "SPDLOG_DIR=%~1"
set "GIT_TAG=v1.17.0"
set "GIT_SHALLOW=true"
set "BUILD_DIR=build"

:: Check if Git is installed
git --version >nul 2>&1
if errorlevel 1 (
    echo Git is not installed or not in PATH.
    exit /b 1
)

:: Check if CMake is installed
cmake --version >nul 2>&1
if errorlevel 1 (
    echo CMake is not installed or not in PATH.
    exit /b 1
)

:: Clone the repository
if not exist "%SPDLOG_DIR%" (
  if "%GIT_SHALLOW%"=="true" (
      echo Performing a shallow clone of the repository...
      git clone --branch "%GIT_TAG%" --depth 1 "%GIT_REPOSITORY%" "%1"
  ) else (
      echo Cloning the full repository...
      git clone --branch "%GIT_TAG%" "%GIT_REPOSITORY%" "%1"
  )
) else (
    echo SpdLog already cloned in %~1
    exit /b 1
)

:: Check for errors
if errorlevel 1 (
    echo Failed to clone the repository.
    exit /b 1
) else (
    echo Repository cloned successfully.
)

:: Navigate to the cloned directory
cd "%1"
if errorlevel 1 (
    echo Failed to navigate to the cloned directory.
    exit /b 1
)

:: Create build directory
if not exist "%BUILD_DIR%" (
    mkdir "%BUILD_DIR%"
)

cd "%BUILD_DIR%"
if errorlevel 1 (
    echo Failed to create or navigate to build directory.
    exit /b 1
)

:: Configure and build Release binaries
echo Configuring Release build...
cmake -DCMAKE_BUILD_TYPE=Release ..
if errorlevel 1 (
    echo Failed to configure Release build.
    exit /b 1
)

echo Building Release binaries...
cmake --build . --config Release
if errorlevel 1 (
    echo Failed to build Release binaries.
    exit /b 1
) else (
    echo Release binaries built successfully.
)

:: Configure and build Debug binaries
echo Configuring Debug build...
cmake -DCMAKE_BUILD_TYPE=Debug ..
if errorlevel 1 (
    echo Failed to configure Debug build.
    exit /b 1
)

echo Building Debug binaries...
cmake --build . --config Debug
if errorlevel 1 (
    echo Failed to build Debug binaries.
    exit /b 1
) else (
    echo Debug binaries built successfully.
)

endlocal
