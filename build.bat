@echo off
rem Build SKSEMenuTitleTranslate.dll (MSVC x64, C++20, static CRT, reproducible, no external dependencies)
setlocal
set ROOT=%~dp0

set VCVARS=C:/Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat
if not exist "%VCVARS%" (
  set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
  if exist "%VSWHERE%" (
    for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSPATH=%%i"
    if defined VSPATH set "VCVARS=%VSPATH%\VC\Auxiliary\Build\vcvars64.bat"
  )
)
if not exist "%VCVARS%" (
  echo [error] vcvars64.bat not found. Please edit VCVARS in build.bat to your Visual Studio path.
  exit /b 1
)
call "%VCVARS%" >nul

if not exist "%ROOT%build" mkdir "%ROOT%build"
cl /nologo /O2 /std:c++20 /EHsc /MT /utf-8 /W3 /Brepro /Fo"%ROOT%build\\" /Fe"%ROOT%build\\SKSEMenuTitleTranslate.dll" /LD "%ROOT%plugin.cpp" /link /DLL /NOLOGO /Brepro /PDBALTPATH:SKSEMenuTitleTranslate.pdb
if errorlevel 1 exit /b 1
echo [ok] %ROOT%build\SKSEMenuTitleTranslate.dll
