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
if /I "%~1"=="bosses-plus" goto full
if /I "%~1"=="bosses" goto bosses
if not "%~1"=="" goto offline
echo Optional Pro+, Dynamic+ and Adaptive+ add Luigi, Sheik and Captain Falcon.
echo For offline setup, drop a folder with all three model files onto Models.cmd.
choice /C YNBF /N /M "Download Plus (121 MB) [Y], cancel [N], Core (286 MB) [B], or Bosses+ (827 MB, Core required) [F]? "
if errorlevel 5 exit /b 1
if errorlevel 4 goto full
if errorlevel 3 goto bosses
if errorlevel 2 exit /b 0
if not errorlevel 1 exit /b 0
"App\python\python.exe" -u -B -X utf8 -m native.pro_ai --download-plus
goto done
:full
if not "%~2"=="" goto localfull
"App\python\python.exe" -u -B -X utf8 -m native.pro_ai --download-bosses-plus
goto done
:localfull
"App\python\python.exe" -u -B -X utf8 -m native.pro_ai --add-bosses-plus "%~2"
goto done
:bosses
if not "%~2"=="" goto localbosses
"App\python\python.exe" -u -B -X utf8 -m native.pro_ai --download-bosses
goto done
:localbosses
"App\python\python.exe" -u -B -X utf8 -m native.pro_ai --add-bosses "%~2"
goto done
:offline
"App\python\python.exe" -u -B -X utf8 -m native.pro_ai --add "%~1"
:done
set "result=%errorlevel%"
pause
exit /b %result%
