@echo off
setlocal
cd /d "%~dp0"
python -B tools\prepare.py %*
if errorlevel 1 (
 echo Preparation failed. Check the game folders and build requirements.
 if "%~1"=="" pause
 exit /b 1
)
echo Ready. Open out\Start-Solo.cmd, Start-AB.cmd, Start-ABC.cmd or LAN-A/B/C.cmd.
if "%~1"=="" pause
