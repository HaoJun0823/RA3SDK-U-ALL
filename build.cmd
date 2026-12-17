@echo off
setlocal
cd /d "%~dp0"
if /i "%VSCMD_ARG_TGT_ARCH%"=="x86" goto build
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" exit /b 2
for /f "usebackq tokens=*" %%v in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%v"
if not defined VSROOT exit /b 3
call "%VSROOT%\VC\Auxiliary\Build\vcvars32.bat" || exit /b 4
:build
if not exist build mkdir build
if not exist out\Assets mkdir out\Assets
pushd build
cl /nologo /MT /EHsc /std:c++17 /utf-8 /W4 /LD ..\chiyou\CYNetwork.cpp ..\chiyou\Ep1Native.cpp ..\chiyou\Ep1Lobby.cpp /link /OUT:..\out\Assets\CYPair.asi || exit /b 5
cl /nologo /MT /EHsc /std:c++17 /utf-8 /W4 ..\chiyou\LobbyHostCheck.cpp ..\chiyou\CYNetwork.cpp /Fe:LobbyHostCheck.exe || exit /b 6
LobbyHostCheck.exe || exit /b 7
popd
set "CSC=%WINDIR%\Microsoft.NET\Framework\v4.0.30319\csc.exe"
"%CSC%" /nologo /platform:x86 /reference:System.Windows.Forms.dll /optimize+ /define:HOST /out:out\EP1-A.exe launcher\Launcher.cs || exit /b 8
"%CSC%" /nologo /platform:x86 /reference:System.Windows.Forms.dll /optimize+ /define:CLIENT_B /out:out\EP1-B.exe launcher\Launcher.cs || exit /b 9
"%CSC%" /nologo /platform:x86 /reference:System.Windows.Forms.dll /optimize+ /define:CLIENT_C /out:out\EP1-C.exe launcher\Launcher.cs || exit /b 10
copy /y third_party\ual\winmm.dll out\Assets\winmm.dll >nul || exit /b 11
for %%f in (launcher\*.cmd launcher\LAN.example.txt) do copy /y "%%f" "out\%%~nxf" >nul || exit /b 12
echo Build and loopback checks passed. Run prepare.cmd before playing.
