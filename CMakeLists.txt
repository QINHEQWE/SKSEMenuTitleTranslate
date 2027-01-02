cmake_minimum_required(VERSION 3.21)

project(SKSEMenuTitleTranslate VERSION 2.3.2 LANGUAGES CXX RC)

# One DLL covers Skyrim SE 1.5.97 and AE 1.6.x/1.7.x (CommonLibSSE-NG multi-targeting).
set(ENABLE_SKYRIM_SE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_AE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_VR OFF CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(SKSE_SUPPORT_XBYAK OFF CACHE BOOL "" FORCE)
# This plugin performs no memory patching/trampolines, so hde64/minhook is not needed.
set(SKSE_SUPPORT_PATCH_SAFETY OFF CACHE BOOL "" FORCE)
set(COMMONLIB_ENABLE_IPO OFF CACHE BOOL "" FORCE)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE OFF)

# Match CommonLibSSE-NG and x64-windows-static dependencies (static CRT, no MSVC runtime redist needed).
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")

if(DEFINED ENV{VCPKG_ROOT} AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")
endif()

set(COMMONLIBSSE_NG_DIR "${CMAKE_CURRENT_SOURCE_DIR}/extern/CommonLibSSE-NG" CACHE PATH "CommonLibSSE-NG source directory")
if(NOT EXISTS "${COMMONLIBSSE_NG_DIR}/CMakeLists.txt")
    message(FATAL_ERROR
        "CommonLibSSE-NG not found at ${COMMONLIBSSE_NG_DIR}. "
        "Pass -DCOMMONLIBSSE_NG_DIR=<path-to-CommonLibSSE-NG> when configuring.")
endif()
message(STATUS "CommonLibSSE-NG: ${COMMONLIBSSE_NG_DIR}")

add_subdirectory("${COMMONLIBSSE_NG_DIR}" CommonLibSSE)

configure_file(${CMAKE_CURRENT_SOURCE_DIR}/version.rc.in ${CMAKE_CURRENT_BINARY_DIR}/version.rc @ONLY)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/SKSEMenuTitleTranslate.ini.example ${CMAKE_CURRENT_BINARY_DIR}/SKSEMenuTitleTranslate.ini.example COPYONLY)

add_library(SKSEMenuTitleTranslate SHARED
    plugin.cpp
    ${CMAKE_CURRENT_BINARY_DIR}/version.rc
)

target_compile_definitions(SKSEMenuTitleTranslate PRIVATE
    SKMT_VER_MAJOR=${PROJECT_VERSION_MAJOR}
    SKMT_VER_MINOR=${PROJECT_VERSION_MINOR}
    SKMT_VER_PATCH=${PROJECT_VERSION_PATCH}
    SKMT_VER_BUILD=0
    SKMT_VERSION_STRING="${PROJECT_VERSION}"
)

target_link_libraries(SKSEMenuTitleTranslate PRIVATE CommonLibSSE::CommonLibSSE)

set_target_properties(SKSEMenuTitleTranslate PROPERTIES
    OUTPUT_NAME "SKSEMenuTitleTranslate"
    PREFIX ""
)

if(MSVC)
    target_compile_options(SKSEMenuTitleTranslate PRIVATE
        /W3 /permissive- /utf-8 /Zc:preprocessor /EHsc
    )
    target_link_options(SKSEMenuTitleTranslate PRIVATE /BREPRO /PDBALTPATH:SKSEMenuTitleTranslate.pdb)
    set_source_files_properties(${CMAKE_CURRENT_BINARY_DIR}/version.rc PROPERTIES COMPILE_FLAGS "/I${CMAKE_CURRENT_BINARY_DIR}")
endif()
