@echo off
setlocal
cd /d "%~dp0" || exit /b 1
if not exist "bin\appdata\native\mods\b3wt-hud\mod.ini" (
 echo Extract the entire build into a writable folder.
 pause
 exit /b 1
)
start "" "%~dp0Upgrades.exe"
