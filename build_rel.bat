@echo off
REM build_rel.bat - Release Build und ZIP-Archive für KLUTECH DISK COPY
REM Version: 0.2701
REM Autor: Otacon86 / KLUTECH

REM -- Variablen initialisieren ---
set ERRORLEVEL_SAVE=0
set BUILD_SUCCESS=0
set ZIP_CREATED=""

REM -- Hilfe anzeigen, falls keine Parameter ---
if "%1"=="--help" (
    echo.
    echo build_rel.bat - Erstellt Release-Archive für KLUTECH DISK COPY (Version 0.2701).
    echo.
    echo Ablauf:
    echo   [1/4] DOS-Build (build_dos.bat)
    echo   [2/4] Win9x-Build (win9x.bat)
    echo   [3/4] WinNT-Build (winnt.bat) - optional/Placeholder
    echo   [4/4] ZIP-Releases erstellen (make_releases.py)
    echo.
    goto eof
)

REM -- Schritt 1: DOS-Build ---
echo.
echo [1/4] Starte DOS-Build...
call build_dos.bat
if errorlevel 1 (
    echo FEHLER: DOS-Build fehlgeschlagen (Exit-Code %errorlevel%).
    set ERRORLEVEL_SAFE=1
    goto prüfen
)
set BUILD_SUCCESS=1
echo ERFOLG: DOS-Build abgeschlossen.

REM -- Schritt 2: Win9x-Build ---
echo.
echo [2/4] Starte Win9x-Build...
call win9x.bat
if errorlevel 1 (
    echo FEHLER: Win9x-Build fehlgeschlagen (Exit-Code %errorlevel%).
    set ERRORLEVEL_SAFE=1
    goto prüfen
)
echo ERFOLG: Win9x-Build abgeschlossen.

REM -- Schritt 3: WinNT-Build (optional/Placeholder) ---
echo.
echo [3/4] Starte WinNT-Build (Placeholder)...
call winnt.bat
if errorlevel 1 (
    echo FEHLER: WinNT-Build fehlgeschlagen (Exit-Code %errorlevel%).
    set ERRORLEVEL_SAFE=1
    goto prüfen
)
echo INFO: WinNT-Build als Platzhalter abgeschlossen (keine Quelldateien vorhanden).

REM -- Schritt 4: ZIP-Releases erstellen ---
echo.
echo [4/4] Erstelle ZIP-Archive...
python SCRIPTS\make_releases.py
if errorlevel 1 (
    echo.
    echo FEHLER: ZIP-Erstellung fehlgeschlagen.
    echo Hinweis: Python muss im PATH stehen oder SCRIPTS\\make_replies.py muss vorhanden sein.
    echo Wenn Python nicht verfuegbar ist, führe manuell aus:
    echo   python SCRIPTS\make_releases.py dos
    set ERRORLEVEL_SAFE=1
    goto eof
)
echo ERFOLG: ZIP-Archive erstellt.
set ZIP_CREATED=1

:prüfen
echo.
echo -----------------------------------------------
echo Zusammenfassung des Builds
echo -----------------------------------------------

if %ERRORLEVEL_SAFE%==1 (
    echo Es ist ein Fehler aufgetreten. Siehe oben für Details.
) else (
    echo Alle gewuenschten Schritte erfolgreich abgeschlossen.
)

if %BUILD_SUCCESS%==1 (
    echo - DOS-Build: ERFOLGREICH
) else (
    echo - DOS-Build: OVERPRUEFT / SKIPPED
)

if %ZIP_CREATED%==1 (
    echo.
    echo Erstellte ZIP-Archive in Releases\):
    dir Releases\KDSKCPY-*.zip /-b 2>nul || echo   (keine ZIPs gefunden)
)

echo.
echo Fertig.
pause
exit /b %ERRORLEVEL_SAFE%

:eof
echo.
echo Nutzung: build_rel.bat [--help]
echo.
echo Credits: Otacon86 / KLUTECH