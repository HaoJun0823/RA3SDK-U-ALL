@echo off
setlocal
cd /d "%~dp0"
start "" "%~dp0EP1-A.exe" --local
start "" "%~dp0EP1-B.exe" --local
start "" "%~dp0EP1-C.exe" --local
