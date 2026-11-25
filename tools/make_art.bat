@echo off
rem Builds and runs ArtGenerator, which writes the sample artwork into
rem resources\images\art and resources\images\avatars.
rem Build FASTGram (Debug x64) once first, so bin\Debug\raylib.lib exists.

set PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%
set VSWHERE="%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq tokens=*" %%i in (`%VSWHERE% -latest -property installationPath`) do set VSPATH=%%i
call "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" >nul

cd /d "%~dp0"
if not exist build mkdir build
cl /nologo /std:c++17 /EHsc /MDd /I"..\build\external\raylib-master\src" ArtGenerator.cpp /Fo:build\ /Fe:build\ArtGenerator.exe /link "..\bin\Debug\raylib.lib" winmm.lib gdi32.lib opengl32.lib user32.lib shell32.lib
if errorlevel 1 exit /b 1
build\ArtGenerator.exe
