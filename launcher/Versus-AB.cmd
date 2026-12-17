@echo off
setlocal
cd /d "%~dp0"
start "" "%~dp0EP1-A.exe" --versus --duo --local
start "" "%~dp0EP1-B.exe" --versus --duo --local
