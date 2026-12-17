@echo off
setlocal
cd /d "%~dp0"
start "" "%~dp0EP1-A.exe" --duo
start "" "%~dp0EP1-B.exe" --duo
