@echo off
rem Build SKSEMenuTitleTranslate.dll with CommonLibSSE-NG (MSVC x64, static CRT, SE+AE multi-version).
rem Optional environment overrides:
rem   VCPKG_ROOT, COMMONLIBSSE_NG_DIR
setlocal EnableExtensions EnableDelayedExpansion
set "ROOT=%~dp0"
if "%ROOT:~-1%"=="\" set "ROOT=%ROOT:~0,-1%"

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "!VSWHERE!" (
  echo [error] vswhere.exe not found. Install Visual Studio 2022 with C++ x64 tools.
  exit /b 1
)
set "VS="
for /f "usebackq delims=" %%P in (`""!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath"`)  do set "VS=%%P"
if not defined VS (
  echo [error] Visual Studio 2022 with MSVC x64 toolset not found.
  exit /b 1
)

set "VCVER="
if exist "!VS!\VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt" (
  for /f "usebackq delims=" %%V in ("!VS!\VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt") do set "VCVER=%%V"
)
set "VC=!VS!\VC\Tools\MSVC\!VCVER!"
if not exist "!VC!\bin\Hostx64\x64\cl.exe" (
  echo [error] MSVC x64 compiler not found at !VC!. Edit build.bat or run from a VS x64 developer prompt.
  exit /b 1
)

set "SDKROOT=%ProgramFiles(x86)%\Windows Kits\10"
set "SDKV="
for /f "delims=" %%D in ('dir /b /ad /o-n "!SDKROOT!\Include" 2^>nul') do (
  if not defined SDKV if exist "!SDKROOT!\Include\%%D\ucrt" set "SDKV=%%D"
)
if not defined SDKV (
  echo [error] Windows 10/11 SDK not found under !SDKROOT!\Include.
  exit /b 1
)

set "CMAKE=!VS!\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
set "NINJA=!VS!\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
if not exist "!CMAKE!" (
  echo [error] CMake not found at !CMAKE!. Install the VS CMake component or edit CMAKE in build.bat.
  exit /b 1
)

if not defined VCPKG_ROOT set "VCPKG_ROOT=C:\dev\vcpkg"
if not defined COMMONLIBSSE_NG_DIR set "COMMONLIBSSE_NG_DIR=!ROOT!\extern\CommonLibSSE-NG"

set "VPI=!VCPKG_ROOT!\installed\x64-windows-static"
set "PATH=!VC!\bin\Hostx64\x64;!PATH!"
set "INCLUDE=!VC!\include;!SDKROOT!\Include\!SDKV!\ucrt;!SDKROOT!\Include\!SDKV!\shared;!SDKROOT!\Include\!SDKV!\um;!SDKROOT!\Include\!SDKV!\winrt;!VPI!\include"
set "LIB=!VC!\lib\x64;!SDKROOT!\Lib\!SDKV!\ucrt\x64;!SDKROOT!\Lib\!SDKV!\um\x64"
set "HTTP_PROXY="
set "HTTPS_PROXY="
set "http_proxy="
set "https_proxy="
set "ALL_PROXY="
set "all_proxy="

if not exist "!ROOT!\build\build.ninja" (
  "!CMAKE!" -B "!ROOT!\build" -S "!ROOT!" -G Ninja ^
    -DCMAKE_MAKE_PROGRAM="!NINJA!" ^
    -DCMAKE_C_COMPILER="!VC!\bin\Hostx64\x64\cl.exe" ^
    -DCMAKE_CXX_COMPILER="!VC!\bin\Hostx64\x64\cl.exe" ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_TOOLCHAIN_FILE="!VCPKG_ROOT!\scripts\buildsystems\vcpkg.cmake" ^
    -DVCPKG_MANIFEST_MODE=OFF ^
    -DVCPKG_TARGET_TRIPLET=x64-windows-static ^
    -DENABLE_SKYRIM_SE=ON -DENABLE_SKYRIM_AE=ON -DENABLE_SKYRIM_VR=OFF -DBUILD_TESTS=OFF ^
    -DCOMMONLIBSSE_NG_DIR="!COMMONLIBSSE_NG_DIR!" || exit /b 1
)

"!CMAKE!" --build "!ROOT!\build" %* || exit /b 1
echo [ok] !ROOT!\build\SKSEMenuTitleTranslate.dll
