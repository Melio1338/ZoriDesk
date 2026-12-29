@echo off
cd /d "%~dp0"
for /f "usebackq tokens=*" %%V in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%V"
if not defined VSROOT set "VSROOT=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
cl /nologo /O2 /EHsc /W3 /utf-8 /std:c++17 /DNOMINMAX /DUNICODE /D_UNICODE test.cpp /Fe:test.exe /link User32.lib Gdi32.lib dwrite.lib d2d1.lib ole32.lib dwmapi.lib windowscodecs.lib || exit /b 1
test.exe
