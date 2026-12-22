@echo off
REM build_winnt.bat - Build KLUTECH DISK COPY WinNT
REM Version: 0.2701
REM Autor: Otacon86 / KLUTECH

setlocal EnableExtensions

if defined WATCOM goto watcom_set
set "WATCOM=d:\watcom"
:watcom_set
if not exist "%WATCOM%" (
    echo ERROR: WATCOM-Verzeichnis "%WATCOM%" nicht gefunden.
    exit /b 1
)

set "PATH=%WATCOM%\binnt64;%WATCOM%\binnt;%WATCOM%\binw;%PATH%"
set "INCLUDE=%WATCOM%\h;%WATCOM%\h\nt;SRC\COMMON;SRC\WIN\WINNT"

if not exist "OBJ\WINNT" mkdir "OBJ\WINNT"
if not exist "BIN\WINNT" mkdir "BIN\WINNT"

"%WATCOM%\binnt64\wmake" -f SRC\WIN\WINNT\KDSKCPYNT.MAK
set "BUILD_RC=%ERRORLEVEL%"
if not "%BUILD_RC%"=="0" (
    echo FEHLER: WinNT-Build fehlgeschlagen - Exit-Code: %BUILD_RC%.
    exit /b %BUILD_RC%
)

endlocal & exit /b 0