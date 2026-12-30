cmake_minimum_required(VERSION 3.20)
project(ovcm_upstream_workspace LANGUAGES C CXX)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "The upstream adapter workspace currently targets Windows x64")
endif()

include(CTest)
option(OVCM_BUILD_MFT "Build the upstream-backed Media Foundation Transform and CLI" ON)
option(OVCM_BUILD_DIRECTSHOW "Build the upstream-backed DirectShow filters" OFF)
option(OVCM_BUILD_FFMPEG_BRIDGE "Build the upstream-backed FFmpeg C ABI bridge" ON)
set(DIRECTSHOW_BASECLASSES_SOURCE_DIR "" CACHE PATH "Microsoft DirectShow BaseClasses source directory")
set(DIRECTSHOW_BASECLASSES_INCLUDE_DIR "" CACHE PATH "Directory containing streams.h")
set(DIRECTSHOW_BASECLASSES_LIBRARY "" CACHE FILEPATH "Path to the x64 strmbase.lib")

set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build upstream codec libraries as static libraries" FORCE)
set(INSTALL_DOCS OFF CACHE BOOL "Do not install third-party documentation from this workspace" FORCE)
set(INSTALL_PKG_CONFIG_MODULE OFF CACHE BOOL "Do not install pkg-config metadata from this workspace" FORCE)
set(INSTALL_CMAKE_PACKAGE_MODULE OFF CACHE BOOL "Do not install package exports from this workspace" FORCE)

add_subdirectory(libogg)
add_subdirectory(libvorbis)

if(OVCM_BUILD_MFT)
  set(OVCM_USE_UPSTREAM_LIBS ON)
  add_subdirectory(mf-transform)
endif()

if(OVCM_BUILD_DIRECTSHOW)
  set(OVCM_USE_UPSTREAM_LIBS ON)
  add_subdirectory(directshow)
endif()

if(OVCM_BUILD_FFMPEG_BRIDGE)
  set(OVCM_USE_UPSTREAM_LIBS ON)
  add_subdirectory(ffmpeg/bridge)
endif()
