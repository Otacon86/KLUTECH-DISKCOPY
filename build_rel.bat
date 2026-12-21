@echo off
REM build_rel.bat - Release Build und ZIP-Archive fuer KLUTECH DISK COPY
REM Version: 0.2701
REM Autor: Otacon86 / KLUTECH

setlocal

REM -- Variablen initialisieren ---
set "ORIG_PATH=%PATH%"
set "BUILD_RC=0"
set "DOS_OK=0"
set "WIN9X_OK=0"
set "WINNT_OK=0"
set "ZIP_CREATED=0"

REM -- Hilfe anzeigen ---
if /i "%~1"=="--help" goto :help
if /i "%~1"=="-h" goto :help
if "%~1"=="/?" goto :help

REM -- Releases-Verzeichnis sicherstellen ---
if not exist "Releases" mkdir "Releases"

REM -- Schritt 1: DOS-Build ---
echo.
echo [1/4] Starte DOS-Build...
call build_dos.bat
set "STEP_RC=%ERRORLEVEL%"
set "PATH=%ORIG_PATH%"
if not "%STEP_RC%"=="0" (
    echo FEHLER: DOS-Build fehlgeschlagen ^(Exit-Code %STEP_RC%^).
    set "BUILD_RC=%STEP_RC%"
    goto :summary
)
set "DOS_OK=1"
echo ERFOLG: DOS-Build abgeschlossen.

REM -- Schritt 2: Win9x-Build ---
echo.
echo [2/4] Starte Win9x-Build...
call build_win9x.bat
set "STEP_RC=%ERRORLEVEL%"
set "PATH=%ORIG_PATH%"
if not "%STEP_RC%"=="0" (
    echo FEHLER: Win9x-Build fehlgeschlagen ^(Exit-Code %STEP_RC%^).
    set "BUILD_RC=%STEP_RC%"
    goto :summary
)
set "WIN9X_OK=1"
echo ERFOLG: Win9x-Build abgeschlossen.

REM -- Schritt 3: WinNT-Build ---
echo.
echo [3/4] Starte WinNT-Build...
call build_winnt.bat
set "STEP_RC=%ERRORLEVEL%"
set "PATH=%ORIG_PATH%"
if not "%STEP_RC%"=="0" (
    echo FEHLER: WinNT-Build fehlgeschlagen ^(Exit-Code %STEP_RC%^).
    set "BUILD_RC=%STEP_RC%"
    goto :summary
)
set "WINNT_OK=1"
echo ERFOLG: WinNT-Build abgeschlossen.

REM -- Schritt 4: ZIP-Releases erstellen ---
echo.
echo [4/4] Erstelle ZIP-Archive...
python SCRIPTS\make_releases.py
set "STEP_RC=%ERRORLEVEL%"
if not "%STEP_RC%"=="0" (
    echo.
    echo FEHLER: ZIP-Erstellung fehlgeschlagen ^(Exit-Code %STEP_RC%^).
    echo Hinweis: Python muss im PATH stehen und SCRIPTS\make_releases.py muss vorhanden sein.
    echo Wenn Python nicht verfuegbar ist, fuehre manuell aus:
    echo   python SCRIPTS\make_releases.py dos
    set "BUILD_RC=%STEP_RC%"
    goto :summary
)
echo ERFOLG: ZIP-Archive erstellt.
set "ZIP_CREATED=1"

:summary
echo.
echo -----------------------------------------------
echo Zusammenfassung des Builds
echo -----------------------------------------------

if not "%BUILD_RC%"=="0" (
    echo Es ist ein Fehler aufgetreten ^(Exit-Code %BUILD_RC%^). Siehe oben fuer Details.
) else (
    echo Alle gewuenschten Schritte erfolgreich abgeschlossen.
)

if "%DOS_OK%"=="1" (
    echo - DOS-Build:   ERFOLGREICH
) else (
    echo - DOS-Build:   FEHLGESCHLAGEN / UEBERPRUEFT
)

if "%WIN9X_OK%"=="1" (
    echo - Win9x-Build: ERFOLGREICH
) else (
    echo - Win9x-Build: FEHLGESCHLAGEN / UEBERSPRUNGEN
)

if "%WINNT_OK%"=="1" (
    echo - WinNT-Build: ERFOLGREICH
) else (
    echo - WinNT-Build: FEHLGESCHLAGEN / UEBERSPRUNGEN
)

if "%ZIP_CREATED%"=="1" (
    echo.
    echo Erstellte ZIP-Archive in Releases\:
    dir /b Releases\KDSKCPY-*.zip 2>nul || echo   ^(keine ZIPs gefunden^)
)

echo.
echo Fertig.
echo Credits: Otacon86 / KLUTECH
endlocal & exit /b %BUILD_RC%

:help
echo.
echo build_rel.bat - Erstellt Release-Archive fuer KLUTECH DISK COPY (Version 0.2701).
echo.
echo Ablauf:
echo   [1/4] DOS-Build (build_dos.bat)
echo   [2/4] Win9x-Build (build_win9x.bat)
echo   [3/4] WinNT-Build (build_winnt.bat)
echo   [4/4] ZIP-Releases erstellen (SCRIPTS\make_releases.py)
echo.
echo Nutzung: build_rel.bat [--help]
echo Credits: Otacon86 / KLUTECH
endlocal & exit /b 0
