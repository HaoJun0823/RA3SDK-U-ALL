@echo off
setlocal
cd /d "%~dp0"
python -B tools\repair_skirmish.py
pause
