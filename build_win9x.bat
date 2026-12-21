@echo off
REM build_win9x.bat - Build KLUTECH DISK COPY Win9x (Windows 95/98/ME)
REM Version: 0.2701
REM Autor: Otacon86 / KLUTECH
REM Nutzt Open Watcom V2 (D:\WATCOM)
REM Ausgabe: BIN\WIN9X\KDSKCPYW.EXE

setlocal EnableExtensions

if defined WATCOM goto watcom_set
set "WATCOM=d:\watcom"
:watcom_set
if not exist "%WATCOM%" (
    echo ERROR: WATCOM-Verzeichnis "%WATCOM%" nicht gefunden.
    echo Bitte WATCOM auf Open Watcom V2 setzen.
    exit /b 1
)

set "PATH=%WATCOM%\binnt64;%WATCOM%\binnt;%PATH%"
set "INCLUDE=%WATCOM%\h;%WATCOM%\h\nt;SRC\COMMON;SRC\WIN\WIN9X"

if not exist "BIN\WIN9X" mkdir "BIN\WIN9X"
if not exist "OBJ\WIN9X" mkdir "OBJ\WIN9X"

REM Vorherige Instanzen beenden, um Dateisperren zu vermeiden
taskkill /f /im KDSKCPYW.EXE >nul 2>&1
if exist "BIN\WIN9X\KDSKCPYW.EXE" (
    del /f /q "BIN\WIN9X\KDSKCPYW.OLD" >nul 2>&1
    ren "BIN\WIN9X\KDSKCPYW.EXE" KDSKCPYW.OLD >nul 2>&1
    del /f /q "BIN\WIN9X\KDSKCPYW.OLD" >nul 2>&1
)

echo.
echo Starte Win9x-Build mit Open Watcom V2...
echo WATCOM: %WATCOM%
echo MAK-Datei: SRC\WIN\WIN9X\KDSKCPYW.MAK
echo Objekte/Fehler: OBJ\WIN9X\
echo Ausgabe: BIN\WIN9X\KDSKCPYW.EXE
echo.

"%WATCOM%\binnt64\wmake" -f SRC\WIN\WIN9X\KDSKCPYW.MAK clean
if errorlevel 1 (
    echo FEHLER: wmake clean fehlgeschlagen.
    exit /b %ERRORLEVEL%
)

"%WATCOM%\binnt64\wmake" -f SRC\WIN\WIN9X\KDSKCPYW.MAK
set "BUILD_RC=%ERRORLEVEL%"

if not "%BUILD_RC%"=="0" (
    echo.
    echo FEHLER: Win9x-Build ist fehlgeschlagen - Exit-Code: %BUILD_RC%.
    exit /b %BUILD_RC%
)

if not exist "BIN\WIN9X\KDSKCPYW.EXE" (
    echo.
    echo FEHLER: BIN\WIN9X\KDSKCPYW.EXE wurde nicht erstellt!
    exit /b 1
)

echo.
echo ERFOLG: Win9x-Build abgeschlossen.
for %%F in ("BIN\WIN9X\KDSKCPYW.EXE") do echo Ausgabe: %%~fF (%%~zF Bytes, %%~tF)
if exist "OBJ\WIN9X\KDSKCPYW.RES" (
    for %%R in ("OBJ\WIN9X\KDSKCPYW.RES") do echo Resource: %%~fR (%%~zR Bytes)
) else (
    echo WARNUNG: OBJ\WIN9X\KDSKCPYW.RES nicht gefunden!
)

endlocal
exit /b 0