@echo off
cd /d "%~dp0"
for /f "usebackq tokens=*" %%V in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%V"
if not defined VSROOT set "VSROOT=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
set "folder=%TEMP%\zori-hub-%RANDOM%-%RANDOM%"
mkdir "%folder%" || exit /b 1
cl /nologo /O2 /EHsc /MT /utf-8 /std:c++17 /DNOMINMAX /DUNICODE /D_UNICODE test.cpp /Fo"%folder%\test.obj" /Fe:"%folder%\test.exe" /link windowsapp.lib user32.lib dwmapi.lib ntdll.lib userenv.lib ws2_32.lib dbghelp.lib synchronization.lib || exit /b 1
"%folder%\test.exe" %*
set "rc=%errorlevel%"
del /q "%folder%\test.exe" "%folder%\test.obj"
rmdir "%folder%"
exit /b %rc%
