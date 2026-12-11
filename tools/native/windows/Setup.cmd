@echo off
setlocal
cd /d "%~dp0"
set "PYTHONPATH=%CD%\tools"
set "PYTHONUTF8=1"
where git >nul 2>nul || goto :missing
py -3.11 -m venv .local\python || goto :missing
set "PATH=%CD%\.local\python\Scripts;%PATH%"
python -m pip install --only-binary=:all: aiortc==1.17.2 av==18.1.1 cmake==3.31.6 || goto :failed
python -m native.build_windows || goto :failed
echo Setup complete. Drag your clean disc image onto Join.cmd.
pause
exit /b 0
:missing
echo Install x64 Python 3.11 with the py launcher and Git for Windows.
:failed
echo Setup did not complete. Check START-HERE.txt and the first error above.
pause
exit /b 1
