@echo off
cd /d "%~dp0"
for /f "usebackq tokens=*" %%V in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%V"
if not defined VSROOT set "VSROOT=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
set "EDGE_CHECK=%TEMP%\zoridesk-edge-%RANDOM%-%RANDOM%"
cl /nologo /O2 /EHsc /W3 /utf-8 /std:c++17 /DNOMINMAX /DUNICODE /D_UNICODE test.cpp /Fo"%EDGE_CHECK%.obj" /Fe:"%EDGE_CHECK%.exe" || exit /b 1
"%EDGE_CHECK%.exe"
set "rc=%errorlevel%"
del /q "%EDGE_CHECK%.exe" "%EDGE_CHECK%.obj"
exit /b %rc%
