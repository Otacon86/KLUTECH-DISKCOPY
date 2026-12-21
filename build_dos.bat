@echo off
REM build_dos.bat - Build KLUTECH DISK COPY for MS-DOS
REM Version: 0.2701
REM Autor: Otacon86 / KLUTECH

REM -- WATCOM setzen/pruefen ---
if defined WATCOM goto watcom_set
set WATCOM=d:\watcom
:watcom_set
if not exist "%WATCOM%" (
    echo ERROR: WATCOM-Verzeichnis "%WATCOM%" nicht gefunden.
    echo Bitte WATCOM auf Open Watcom V2 setzen.
    exit /b 1
)

REM -- Pfade setzen (direkte Pfade, um PATH-Probleme zu vermeiden) ---
set PATH=%WATCOM%\binnt64;%WATCOM%\binnt
set INCLUDE=%WATCOM%\h;SRC\DOS\INCLUDE;SRC\COMMON

REM -- Verzeichnisse anlegen ---
if not exist BIN\DOS mkdir BIN\DOS
if not exist OBJ\DOS mkdir OBJ\DOS

REM -- DOS-Build starten ---
echo.
echo Starte DOS-Build mit Open Watcom V2...
echo WATCOM: %WATCOM%
echo MAK-Datei: KDSKCPY.MAK
echo Objekte/Fehler: OBJ\DOS\
echo Ausgabe: BIN\DOS\KDSKCPY.EXE
echo.

"%WATCOM%\binnt64\wmake" -f KDSKCPY.MAK
set "BUILD_RC=%ERRORLEVEL%"

REM -- Exit-Code pruefen ---
if not "%BUILD_RC%"=="0" (
    echo.
    echo FEHLER: DOS-Build ist fehlgeschlagen - Exit-Code: %BUILD_RC%.
    exit /b %BUILD_RC%
)

echo.
echo ERFOLG: DOS-Build abgeschlossen.
echo Ausgabe: BIN\DOS\KDSKCPY.EXE
exit /b 0