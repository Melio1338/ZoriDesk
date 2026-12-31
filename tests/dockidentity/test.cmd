@echo off
setlocal
cd /d "%~dp0"
for /f "usebackq tokens=*" %%V in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%V"
if not defined VSROOT set "VSROOT=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
set "CHECK=%TEMP%\zoridesk-dockidentity-%RANDOM%-%RANDOM%"
set "SOURCE=%~dp0..\..\src"
if not "%~1"=="" set "SOURCE=%~f1"
cl /nologo /O2 /EHsc /W3 /utf-8 /std:c++17 /DNOMINMAX /DUNICODE /D_UNICODE /I"%SOURCE%" /D_WIN32_WINNT=0x0A00 "%~2" /Fo"%CHECK%.obj" /Fe:"%CHECK%.exe" /link shell32.lib ole32.lib || exit /b 1
"%CHECK%.exe"
set "rc=%errorlevel%"
del /q "%CHECK%.exe" "%CHECK%.obj"
exit /b %rc%
