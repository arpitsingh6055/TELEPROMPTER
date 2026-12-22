@echo off
rem Builds the app for one processor on an x64 machine: package\compile.cmd x64, or package\compile.cmd arm64
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do set VS=%%i
set TARGET=%1
if "%1"=="arm64" set TARGET=x64_arm64
call "%VS%\VC\Auxiliary\Build\vcvarsall.bat" %TARGET% || exit /b 1
if not exist %1 mkdir %1
rc /nologo /fo %1\app.res app\app.rc || exit /b 1
cl /nologo %2 /std:c++17 /O2 /MT /EHsc /W3 /DUNICODE /D_UNICODE /D_CRT_SECURE_NO_WARNINGS app\teleprompter.cpp %1\app.res /Fo%1\ /Fe:%1\teleprompter.exe /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib ole32.lib oleaut32.lib d3d11.lib dxgi.lib d2d1.lib dwrite.lib dcomp.lib imm32.lib shlwapi.lib advapi32.lib || exit /b 1
