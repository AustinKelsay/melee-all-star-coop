@echo off
setlocal
cd /d "%~dp0"
if not exist "App\python\python.exe" (
    echo Extract the entire ZIP before starting.
    pause
    exit /b 1
)
"App\python\python.exe" -u -B -X utf8 -m native.guest --check "%~1"
set "result=%errorlevel%"
echo Run Report.cmd to save a playtest report.
pause
exit /b %result%
