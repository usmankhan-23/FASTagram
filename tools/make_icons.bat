@echo off
rem Builds and runs IconExporter, which draws the app mark with the app's own
rem AppMark class and writes resources\images\app_icon.png,
rem resources\images\app_mark_mono.png, tools\build\FASTagram.ico and
rem tools\build\logo_preview.png.
rem Build FASTGram (Debug x64) once first, so bin\Debug\raylib.lib exists.

set PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%
set VSWHERE="%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq tokens=*" %%i in (`%VSWHERE% -latest -property installationPath`) do set VSPATH=%%i
call "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" >nul

cd /d "%~dp0"
if not exist build mkdir build
if not exist build\icons mkdir build\icons
cl /nologo /std:c++17 /EHsc /MDd /I"..\src" /I"..\build\external\raylib-master\src" IconExporter.cpp ..\src\ui\widgets\AppMark.cpp ..\src\ui\widgets\Widget.cpp ..\src\ui\widgets\Fonts.cpp ..\src\ui\widgets\UiDraw.cpp ..\src\ui\widgets\Easing.cpp ..\src\core\Theme.cpp ..\src\core\ThemeColour.cpp /Fo:build\icons\ /Fe:build\IconExporter.exe /link "..\bin\Debug\raylib.lib" winmm.lib gdi32.lib opengl32.lib user32.lib shell32.lib
if errorlevel 1 exit /b 1
build\IconExporter.exe
