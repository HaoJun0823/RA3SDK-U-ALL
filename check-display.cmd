@echo off
setlocal
cd /d "%~dp0"
if /i "%VSCMD_ARG_TGT_ARCH%"=="x86" goto check
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq tokens=*" %%v in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%v"
if not defined VSROOT exit /b 3
call "%VSROOT%\VC\Auxiliary\Build\vcvars32.bat" || exit /b 4
:check
if not exist build mkdir build
pushd build
cl /nologo /MT /EHsc /std:c++17 /utf-8 /W4 ..\chiyou\DisplayCheck.cpp /Fe:DisplayCheck.exe || exit /b 5
DisplayCheck.exe || exit /b 6
popd
