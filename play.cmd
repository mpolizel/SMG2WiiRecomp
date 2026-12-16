@echo off
rem Opens the game, with sound. Options go to wiiboot, e.g.: play.cmd --window 1280x720
setlocal
set "PATH=C:\msys64\clang64\bin;%PATH%"
cd /d "%~dp0build\recomp-build" || exit /b 1
start "" /b wiiboot.exe ..\extract --symbols ..\recomp\symbols.tsv --nand ..\nand %*
