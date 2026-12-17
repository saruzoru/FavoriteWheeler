cmake_minimum_required(VERSION 3.25)
project(wheeler VERSION 5.1.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

if("${PROJECT_SOURCE_DIR}" STREQUAL "${PROJECT_BINARY_DIR}")
  message(FATAL_ERROR "in-source builds are not allowed")
endif()

# One DLL for SE 1.5.97, AE 1.6.318-1.6.1179 (Steam/GOG) and 1.7.x through Address Library; VR built, untested.
set(WHEELER_COMMONLIB_DIR "" CACHE PATH "CommonLibSSE-NG 16.7.0+ checkout")
set(WHEELER_JSON_INCLUDE "" CACHE PATH "nlohmann-json include folder")
set(WHEELER_SIMPLEINI_INCLUDE "" CACHE PATH "simpleini include folder")
if(NOT WHEELER_COMMONLIB_DIR)
  message(FATAL_ERROR "Set WHEELER_COMMONLIB_DIR to a CommonLibSSE-NG checkout (see build.cmd)")
endif()

# Prebuilt Dear ImGui 1.89.2 (dx11 + win32 backends) and FreeType with its dependencies, x64-windows-static-md.
set(WHEELER_DEPS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/deps" CACHE PATH "Folder with include/ and lib/ of Dear ImGui 1.89.2 and FreeType (a vcpkg installed tree works)")

if(MSVC)
  file(TO_NATIVE_PATH "${WHEELER_COMMONLIB_DIR}" WHEELER_CLIB_NATIVE)
  file(TO_NATIVE_PATH "${CMAKE_CURRENT_SOURCE_DIR}" WHEELER_SRC_NATIVE)
  file(TO_NATIVE_PATH "${CMAKE_CURRENT_BINARY_DIR}" WHEELER_BIN_NATIVE)
  get_filename_component(WHEELER_PKGS_DIR "${WHEELER_JSON_INCLUDE}/../.." ABSOLUTE)
  file(TO_NATIVE_PATH "${WHEELER_PKGS_DIR}" WHEELER_PKGS_NATIVE)
  add_compile_options(
    "/d1trimfile:${WHEELER_CLIB_NATIVE}\\"
    "/d1trimfile:${WHEELER_COMMONLIB_DIR}/"
    "/d1trimfile:${WHEELER_PKGS_NATIVE}\\"
    "/d1trimfile:${WHEELER_PKGS_DIR}/"
    "/d1trimfile:${WHEELER_SRC_NATIVE}\\"
    "/d1trimfile:${CMAKE_CURRENT_SOURCE_DIR}/"
    "/d1trimfile:${WHEELER_BIN_NATIVE}\\"
    "/d1trimfile:${CMAKE_CURRENT_BINARY_DIR}/"
  )
endif()

set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_SE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_AE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_VR ON CACHE BOOL "" FORCE)
set(COMMONLIB_ENABLE_IPO OFF CACHE BOOL "" FORCE)
set(SKSE_SUPPORT_PATCH_SAFETY OFF CACHE BOOL "" FORCE)
add_subdirectory("${WHEELER_COMMONLIB_DIR}" CommonLib EXCLUDE_FROM_ALL)

file(GLOB_RECURSE WHEELER_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/bin/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/bin/*.h"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/include/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/include/*.h"
)

set(WHEELER_GENERATED "${CMAKE_CURRENT_BINARY_DIR}/generated")
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/cmake/Plugin.h.in" "${WHEELER_GENERATED}/Plugin.h" @ONLY)
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/cmake/version.rc.in" "${WHEELER_GENERATED}/version.rc" @ONLY)

add_library(wheeler SHARED
  ${WHEELER_SOURCES}
  "${CMAKE_CURRENT_SOURCE_DIR}/src/PCH.h"
  "${WHEELER_GENERATED}/Plugin.h"
  "${WHEELER_GENERATED}/version.rc"
)

target_include_directories(wheeler PRIVATE
  "${WHEELER_GENERATED}"
  "${CMAKE_CURRENT_SOURCE_DIR}/src"
  "${WHEELER_DEPS_DIR}/include"
  "${WHEELER_JSON_INCLUDE}"
  "${WHEELER_SIMPLEINI_INCLUDE}"
)

target_link_directories(wheeler PRIVATE "${WHEELER_DEPS_DIR}/lib")
target_link_libraries(wheeler PRIVATE
  CommonLibSSE::CommonLibSSE
  imgui freetype libpng16 zlib bz2 brotlidec-static brotlicommon-static
  d3d11 dxgi dxguid Shell32 Ole32
)

target_precompile_headers(wheeler PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/PCH.h")
target_compile_definitions(wheeler PRIVATE
  NOMINMAX WIN32_LEAN_AND_MEAN _SILENCE_STDEXT_ARR_ITERS_DEPRECATION_WARNING)

if(MSVC)
  target_compile_options(wheeler PRIVATE
    /utf-8 /permissive- /Zc:preprocessor /EHsc /MP /W3 /wd4200
    "$<$<CONFIG:Release>:/Zc:inline;/Ob3>")
  target_link_options(wheeler PRIVATE
    "/PDBALTPATH:wheeler.pdb"
    "$<$<CONFIG:Release>:/INCREMENTAL:NO;/OPT:REF;/OPT:ICF>")
endif()
