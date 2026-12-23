@echo off
setlocal
rem Builds the app for x64 or arm64 on an x64 machine: package\compile.cmd x64, or package\compile.cmd arm64
if "%1"=="" (
    echo Usage: package\compile.cmd x64^|arm64 [extra cl flags]
    exit /b 1
)
set VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe
if not exist "%VSWHERE%" (
    echo ERROR: Visual Studio Installer vswhere.exe not found at "%VSWHERE%". Install Visual Studio 2022/2026 Build Tools with Desktop C++ and Windows 10/11 SDK.
    exit /b 1
)
set VS=
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set VS=%%i
if "%VS%"=="" (
    echo ERROR: MSVC C++ toolchain not found. Install Microsoft.VisualStudio.Component.VC.Tools.x86.x64 and Windows SDK.
    exit /b 1
)
set TARGET=%1
if /I "%1"=="arm64" set TARGET=x64_arm64
call "%VS%\VC\Auxiliary\Build\vcvarsall.bat" %TARGET% || exit /b 1
if not exist %1 mkdir %1
powershell -NoProfile -ExecutionPolicy Bypass -File package\ear.ps1 %1 || exit /b 1
rc /nologo /i app /fo %1\app.res app\app.rc || exit /b 1
rc /nologo /fo %1\ear.res app\ear.rc || exit /b 1
set EAR=sherpa-onnx-c-api.lib sherpa-onnx-core.lib kaldi-hmm-gmm-core.lib kaldi-native-io-core.lib kaldi-decoder-core.lib sherpa-onnx-kaldifst-core.lib sherpa-onnx-fstfar.lib sherpa-onnx-fstlookahead.lib sherpa-onnx-fstngram.lib sherpa-onnx-fst.lib kaldi-native-fbank-core.lib kissfft-float.lib ssentencepiece_core.lib utf8proc.lib onnxruntime.lib
cl /nologo %2 /std:c++17 /O2 /MT /EHsc /W3 /GS /guard:cf /DUNICODE /D_UNICODE /D_CRT_SECURE_NO_WARNINGS /DOWN_EAR app\teleprompter.cpp %1\app.res %1\ear.res /Fo%1\ /Fe:%1\teleprompter.exe /link /SUBSYSTEM:WINDOWS /DYNAMICBASE /NXCOMPAT /HIGHENTROPYVA /GUARD:CF /LIBPATH:ear\%1 %EAR% user32.lib gdi32.lib shell32.lib ole32.lib oleaut32.lib d3d11.lib dxgi.lib d2d1.lib dwrite.lib dcomp.lib imm32.lib shlwapi.lib advapi32.lib || exit /b 1
echo Built %1\teleprompter.exe successfully.
