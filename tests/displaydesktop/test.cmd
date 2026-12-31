@echo off
cd /d "%~dp0"
for /f "usebackq tokens=*" %%V in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%V"
if not defined VSROOT set "VSROOT=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
set "DISPLAY_CHECK=%TEMP%\zoridesk-display-%RANDOM%-%RANDOM%"
cl /nologo /O2 /EHsc /W3 /utf-8 /std:c++17 /DNOMINMAX /DUNICODE /D_UNICODE test.cpp /Fo"%DISPLAY_CHECK%.obj" /Fe:"%DISPLAY_CHECK%.exe" || exit /b 1
"%DISPLAY_CHECK%.exe" %*
set "rc=%errorlevel%"
del /q "%DISPLAY_CHECK%.exe" "%DISPLAY_CHECK%.obj"
if not "%rc%"=="0" exit /b %rc%
pwsh -NoProfile -File keys.ps1 "%DISPLAY_CHECK%.cpp" || exit /b 1
cl /nologo /O2 /EHsc /W3 /utf-8 /std:c++17 /DNOMINMAX /DUNICODE /D_UNICODE "%DISPLAY_CHECK%.cpp" /Fo"%DISPLAY_CHECK%.obj" /Fe:"%DISPLAY_CHECK%.exe" || exit /b 1
"%DISPLAY_CHECK%.exe"
set "rc=%errorlevel%"
del /q "%DISPLAY_CHECK%.exe" "%DISPLAY_CHECK%.obj" "%DISPLAY_CHECK%.cpp"
exit /b %rc%
