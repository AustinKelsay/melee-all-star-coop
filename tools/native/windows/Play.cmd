@echo off
setlocal
cd /d "%~dp0"
if not exist "App\python\pythonw.exe" (
    echo Extract the entire ZIP before starting The Last Heart.
    pause
    exit /b 1
)
start "" "App\python\pythonw.exe" -B -X utf8 -m launcher
exit /b 0
