@echo off
setlocal
cd /d "%~dp0"
if not exist "App\python\python.exe" (
    echo Extract the entire ZIP before starting.
    pause
    exit /b 1
)
if not exist "App\.local\arena\MeleeUnlocked-1.0.70\ProAI\catalog.json" (
    echo Run Check.cmd with your ISO first. Then run Models.cmd again.
    pause
    exit /b 1
)
if not "%~1"=="" goto offline
echo Optional Pro+, Dynamic+ and Adaptive+ add Luigi, Sheik and Captain Falcon.
echo For offline setup, drop a folder with all three model files onto Models.cmd.
choice /C YN /N /M "Download 121 MB from GitHub now? [Y/N] "
if errorlevel 2 exit /b 0
if not errorlevel 1 exit /b 0
"App\python\python.exe" -u -B -X utf8 -m native.pro_ai --download-plus
goto done
:offline
"App\python\python.exe" -u -B -X utf8 -m native.pro_ai --add "%~1"
:done
set "result=%errorlevel%"
pause
exit /b %result%
