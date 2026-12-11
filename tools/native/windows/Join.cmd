@echo off
setlocal
cd /d "%~dp0"
set "PYTHONPATH=%CD%\tools"
set "PYTHONUTF8=1"
if not exist ".local\host\native.version" goto :missing
if "%~1"=="" goto :disc
".local\python\Scripts\python.exe" -m native.play join --disc "%~f1"
if errorlevel 1 goto :failed
pause
exit /b 0
:missing
echo Run Setup.cmd first.
goto :failed
:disc
echo Drag your clean NTSC 1.02 ISO onto Join.cmd.
:failed
pause
exit /b 1
