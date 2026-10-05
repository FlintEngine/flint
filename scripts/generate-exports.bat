:: SPDX-FileCopyrightText: 2025-2026 Manuel Osorio
::
:: SPDX-License-Identifier: MIT
@echo off
setlocal EnableExtensions EnableDelayedExpansion

if "%~3"=="" (
    echo Usage: generate-exports.bat ^<object-dir^> ^<output-def^> ^<dumpbin.exe^>
    exit /b 2
)

set "OBJECT_DIR=%~1"
set "OUTPUT=%~2"
set "DUMPBIN=%~3"

if not exist "%DUMPBIN%" (
    echo ERROR: dumpbin not found:
    echo   %DUMPBIN%
    exit /b 1
)

if not exist "%OBJECT_DIR%" (
    echo ERROR: object directory not found:
    echo   %OBJECT_DIR%
    exit /b 1
)

set "DUMP_OUTPUT=%TEMP%\flint_dump_%RANDOM%_%RANDOM%.txt"
set "FILTERED=%TEMP%\flint_filtered_%RANDOM%_%RANDOM%.txt"
set "SYMBOLS=%TEMP%\flint_symbols_%RANDOM%_%RANDOM%.txt"
set "SORTED=%TEMP%\flint_sorted_%RANDOM%_%RANDOM%.txt"

type nul > "%DUMP_OUTPUT%"
type nul > "%SYMBOLS%"

set /a OBJECT_COUNT=0

for %%F in ("%OBJECT_DIR%\*.obj") do (
    if exist "%%~fF" (
        set /a OBJECT_COUNT+=1

        "%DUMPBIN%" /SYMBOLS "%%~fF" >> "%DUMP_OUTPUT%"

        if errorlevel 1 (
            echo ERROR: dumpbin failed for:
            echo   %%~fF
            del "%DUMP_OUTPUT%" "%FILTERED%" "%SYMBOLS%" "%SORTED%" >nul 2>&1
            exit /b 1
        )
    )
)

if %OBJECT_COUNT% EQU 0 (
    echo ERROR: no .obj files found in:
    echo   %OBJECT_DIR%
    del "%DUMP_OUTPUT%" "%FILTERED%" "%SYMBOLS%" "%SORTED%" >nul 2>&1
    exit /b 1
)

findstr /C:"External" "%DUMP_OUTPUT%" | findstr /V /C:"UNDEF" > "%FILTERED%"

for /f "usebackq tokens=1,* delims=|" %%A in ("%FILTERED%") do (
    set "SYMBOL=%%B"

    for /f "tokens=1" %%S in ("!SYMBOL!") do (
        echo %%S>>"%SYMBOLS%"
    )
)

sort "%SYMBOLS%" /O "%SORTED%"

> "%OUTPUT%" echo LIBRARY Flint
>>"%OUTPUT%" echo EXPORTS

set "PREVIOUS="
set /a EXPORT_COUNT=0

for /f "usebackq delims=" %%S in ("%SORTED%") do (
    if not "%%S"=="!PREVIOUS!" (
        >>"%OUTPUT%" echo     %%S
        set "PREVIOUS=%%S"
        set /a EXPORT_COUNT+=1
    )
)

del "%DUMP_OUTPUT%" "%FILTERED%" "%SYMBOLS%" "%SORTED%" >nul 2>&1

if %EXPORT_COUNT% EQU 0 (
    echo ERROR: no exportable symbols found.
    exit /b 1
)

echo Generated %OUTPUT%
echo Exports: %EXPORT_COUNT%

exit /b 0
