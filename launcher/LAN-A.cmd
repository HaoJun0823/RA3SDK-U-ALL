@echo off
setlocal
cd /d "%~dp0"
"%~dp0EP1-A.exe" --lan
if errorlevel 1 pause
