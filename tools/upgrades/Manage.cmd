@echo off
setlocal
cd /d "%~dp0" || exit /b 1
start "" "%~dp0Upgrades.exe" --manage
