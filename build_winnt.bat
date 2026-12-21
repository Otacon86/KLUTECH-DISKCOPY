@echo off
set WATCOM=d:\watcom
set PATH=%WATCOM%\binnt;%WATCOM%\binw;%PATH%
set INCLUDE=%WATCOM%\h;%WATCOM%\h\nt
if not exist OBJ\WINNT mkdir OBJ\WINNT
if not exist BIN\WINNT mkdir BIN\WINNT
wmake -f SRC\WIN\WINNT\KDSKCPYNT.MAK

