@echo off
REM build.bat - Build-Wrapper fuer KLUTECH DISK COPY (Version 0.2701)
REM Autor: Otacon86 / KLUTECH

setlocal

if "%~1"=="" goto :help
if /i "%~1"=="--help" goto :help
if /i "%~1"=="-h" goto :help
if "%~1"=="/?" goto :help

if /i "%~1"=="dos" (
    call build_dos.bat
    goto :check_rc
)
if /i "%~1"=="win9x" (
    call build_win9x.bat
    goto :check_rc
)
if /i "%~1"=="winnt" (
    call build_winnt.bat
    goto :check_rc
)
if /i "%~1"=="rel" (
    call build_rel.bat
    goto :check_rc
)

echo.
echo FEHLER: Unbekanntes Ziel "%~1".
echo Nutzung: build.bat [dos^|win9x^|winnt^|rel]
endlocal & exit /b 1

:check_rc
set "BUILD_RC=%ERRORLEVEL%"
if not "%BUILD_RC%"=="0" (
    echo.
    echo Build mit Rueckgabecode %BUILD_RC% abgebrochen.
)
endlocal & exit /b %BUILD_RC%

:help
echo.
echo Build-Skripte fuer KLUTECH DISK COPY (Version 0.2701).
echo.
echo Verfuegbare Ziele:
echo   dos    - MS-DOS Target (build_dos.bat, Standard)
echo   win9x  - Windows 9x Target (build_win9x.bat)
echo   winnt  - Windows NT Target (build_winnt.bat)
echo   rel    - Release-Build mit ZIP-Archiven (build_rel.bat)
echo.
echo Nutzung: build.bat [dos^|win9x^|winnt^|rel]
echo Credits: Otacon86 / KLUTECH
endlocal & exit /b 0
