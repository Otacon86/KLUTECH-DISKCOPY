@echo off
REM build.bat - Build wrapper für KLUTECH DISK COPY (Version 0.2701)
REM Autor: Otacon86 / KLUTECH

if "%1"=="" (
    echo.
    echo Build-Skripte fuer KLUTECH DISK COPY (Version 0.2701).
    echo.
    echo Verfuegbare Ziele:
    echo   build_dos.bat  - MS-DOS Target (Standard)
    echo   build_rel.bat  - Release-Build mit ZIP-Archiven
    echo.
    goto eof
)

if "%1"=="dos" call build_dos.bat
if "%1"=="rel" call build_rel.bat
if "%1"=="win9x" call build_win9x.bat

if errorlevel 1 (
    echo.
    echo Build mit Rueckgabecode %errorlevel% abgebrochen.
)
goto eof