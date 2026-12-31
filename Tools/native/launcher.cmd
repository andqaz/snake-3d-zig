@echo off
rem Build the ARM64 launcher with the project icon and a static runtime.
setlocal
pushd "%~dp0..\.."
for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.ARM64 -property installationPath`) do set "VSROOT=%%i"
if not defined VSROOT exit /b 1
call "%VSROOT%\VC\Auxiliary\Build\vcvarsamd64_arm64.bat" || exit /b 1
set "out=Saved\Native59"
echo 1 ICON "Build/Windows/Application.ico" > "%out%\Snake.rc"
rc /nologo /fo "%out%\Snake.res" "%out%\Snake.rc" || exit /b 1
cl /nologo /utf-8 /std:c++17 /W4 /WX /O2 /MT /EHsc /Fo"%out%\Launcher.obj" /Fe"%out%\Snake.exe" Tools\native\Launcher.cpp "%out%\Snake.res" user32.lib /link /MACHINE:ARM64 /SUBSYSTEM:WINDOWS
exit /b %errorlevel%
