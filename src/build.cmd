@echo off
setlocal
cd /d "%~dp0"
for /f "usebackq tokens=*" %%V in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%V"
if not defined VSROOT set "VSROOT=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
set "folder=build"
set "variant="
if /I "%~1"=="portable" (
 set "folder=portable"
 set "variant=/DZORIDESK_PORTABLE"
)
if not exist "%folder%" mkdir "%folder%"
rc /nologo /fo %folder%\zoridesk.res zoridesk.rc
if errorlevel 1 exit /b 1
rustc --edition 2021 --crate-type staticlib -C opt-level=s -C panic=abort -C target-feature=+crt-static files.rs -o "%folder%\files.lib"
if errorlevel 1 exit /b 1
pushd "%folder%"
cl %variant% /nologo /std:c++17 /utf-8 /EHsc /W3 /O2 /MT /DUNICODE /D_UNICODE /DNOMINMAX /D_WIN32_WINNT=0x0A00 ..\main.cpp ..\apps.cpp ..\media.cpp ..\overflow.cpp ..\hubdata.cpp zoridesk.res files.lib ntdll.lib userenv.lib ws2_32.lib dbghelp.lib synchronization.lib /Fe:ZoriDesk.exe /link /SUBSYSTEM:WINDOWS /OPT:REF /OPT:ICF user32.lib gdi32.lib ole32.lib shell32.lib uuid.lib dwmapi.lib d2d1.lib dwrite.lib windowscodecs.lib advapi32.lib
set "result=%errorlevel%"
popd
exit /b %result%
