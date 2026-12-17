@echo off
setlocal
cd /d "%~dp0"
"%~dp0EP1-B.exe" --lan
if errorlevel 1 pause
