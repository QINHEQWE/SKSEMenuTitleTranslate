@echo off
rem Build SKSEMenuTitleTranslate.dll with CommonLibSSE-NG (MSVC x64, static CRT, SE+AE multi-version).
rem Override paths via environment variables if your layout differs:
rem   VCPKG_ROOT, COMMONLIBSSE_NG_DIR, HDE64_SRC_DIR
setlocal EnableExtensions EnableDelayedExpansion
set "ROOT=%~dp0"
if "%ROOT:~-1%"=="\" set "ROOT=%ROOT:~0,-1%"

if not defined VCPKG_ROOT set "VCPKG_ROOT=C:\dev\vcpkg"
if not defined COMMONLIBSSE_NG_DIR set "COMMONLIBSSE_NG_DIR=C:\ftlib\CommonLibSSE-NG"
if not defined HDE64_SRC_DIR set "HDE64_SRC_DIR=D:\git\LegSeatFix\build\_deps\hde64-src"

set "CMAKE=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
set "NINJA=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
set "VC=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207"
set "SDK=C:\Program Files (x86)\Windows Kits\10"
set "SDKV=10.0.26100.0"

if not exist "!VC!\bin\Hostx64\x64\cl.exe" (
  echo [error] MSVC x64 toolset not found. Edit VC in build.bat or run from a VS x64 developer prompt.
  exit /b 1
)

set "PATH=%VC%\bin\Hostx64\x64;%PATH%"
set "VPI=%VCPKG_ROOT%\installed\x64-windows-static"
set "INCLUDE=%VC%\include;%SDK%\Include\%SDKV%\ucrt;%SDK%\Include\%SDKV%\shared;%SDK%\Include\%SDKV%\um;%SDK%\Include\%SDKV%\winrt;%SDK%\Include\%SDKV%\cppwinrt;%VPI%\include;%VPI%\include\directxtk"
set "LIB=%VC%\lib\x64;%SDK%\Lib\%SDKV%\ucrt\x64;%SDK%\Lib\%SDKV%\um\x64"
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
    -DCOMMONLIBSSE_NG_DIR="!COMMONLIBSSE_NG_DIR!" ^
    -DFETCHCONTENT_SOURCE_DIR_HDE64="!HDE64_SRC_DIR!" || exit /b 1
)

"!CMAKE!" --build "!ROOT!\build" || exit /b 1
echo [ok] !ROOT!\build\SKSEMenuTitleTranslate.dll
