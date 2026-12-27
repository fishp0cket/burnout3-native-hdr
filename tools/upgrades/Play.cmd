@echo off
setlocal
cd /d "%~dp0bin" || exit /b 1
if not exist "appdata\native\mods\b3wt-hud\mod.ini" (
 echo Extract the complete archive to a writable folder first.
 pause
 exit /b 1
)
set "B3PORT_USER_DIR=%CD%\appdata\native"
set "B3NATIVE_SAVES_ROOT="
set "B3_HDR=1"
set "B3_TRACK_640=0"
set "B3_TRACK_FORCE_PACKET=0"
start "" "Burnout3Launcher.exe"
