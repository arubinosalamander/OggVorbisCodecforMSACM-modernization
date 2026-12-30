cmake_minimum_required(VERSION 3.20)
project(ovcm_ffmpeg_bridge LANGUAGES C CXX)

option(OVCM_USE_UPSTREAM_LIBS "Link against the vendored current upstream libogg/libvorbis targets" ON)
set(OGG_SOURCE_DIR "" CACHE PATH "Bundled Ogg RC3 source tree")
set(VORBIS_SOURCE_DIR "" CACHE PATH "Bundled Vorbis RC3 source tree")
if(OVCM_USE_UPSTREAM_LIBS)
  # This project is also built independently by the FFmpeg toolchain. In that
  # case, bring up the exact vendored upstream codec targets here rather than
  # requiring a separate MSVC-built workspace or mixing RC3 libraries in.
  if(NOT TARGET Ogg::ogg OR NOT TARGET Vorbis::vorbisenc)
    if(DEFINED BUILD_TESTING)
      set(_OVCM_PARENT_BUILD_TESTING "${BUILD_TESTING}")
    else()
      set(_OVCM_PARENT_BUILD_TESTING ON)
    endif()
    set(BUILD_TESTING OFF CACHE BOOL "Disable dependency tests in bridge-only builds" FORCE)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build vendored codec dependencies statically" FORCE)
    set(INSTALL_DOCS OFF CACHE BOOL "Disable vendored codec documentation install" FORCE)
    set(INSTALL_PKG_CONFIG_MODULE OFF CACHE BOOL "Disable vendored pkg-config install" FORCE)
    set(INSTALL_CMAKE_PACKAGE_MODULE OFF CACHE BOOL "Disable vendored CMake package install" FORCE)
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../../libogg" "${CMAKE_CURRENT_BINARY_DIR}/libogg")
    add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../../libvorbis" "${CMAKE_CURRENT_BINARY_DIR}/libvorbis")
    set(BUILD_TESTING "${_OVCM_PARENT_BUILD_TESTING}" CACHE BOOL "Build bridge regression tests" FORCE)
  endif()
  set(OGG_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../libogg/include")
  set(VORBIS_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../libvorbis/include")
  set(OGG_LIBRARY ogg)
  set(VORBIS_LIBRARY vorbis)
  set(VORBISENC_LIBRARY vorbisenc)
else()
  if(NOT OGG_SOURCE_DIR OR NOT VORBIS_SOURCE_DIR)
    message(FATAL_ERROR "Set OGG_SOURCE_DIR and VORBIS_SOURCE_DIR to the bundled RC3 source trees")
  endif()
  include("${CMAKE_CURRENT_SOURCE_DIR}/../../mf-transform/cmake/rc3.cmake")
  set(OGG_LIBRARY ogg_rc3)
  set(VORBIS_LIBRARY vorbis_rc3)
  set(VORBISENC_LIBRARY vorbisenc_rc3)
endif()

# The bridge is shared; whichever codec libraries back it must be position-independent.
set_target_properties(${OGG_LIBRARY} ${VORBIS_LIBRARY} ${VORBISENC_LIBRARY} PROPERTIES
  POSITION_INDEPENDENT_CODE ON)

add_library(ovcm_ffmpeg_bridge SHARED ovcm_ffmpeg_bridge.cpp)
target_compile_features(ovcm_ffmpeg_bridge PUBLIC cxx_std_17)
target_compile_definitions(ovcm_ffmpeg_bridge PRIVATE
  OVCM_FFMPEG_BRIDGE_SHARED OVCM_FFMPEG_BRIDGE_BUILD)
target_include_directories(ovcm_ffmpeg_bridge
  PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}"
  PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../mf-transform/include"
    "${OGG_INCLUDE_DIR}"
    "${VORBIS_INCLUDE_DIR}")
target_link_libraries(ovcm_ffmpeg_bridge
  PRIVATE "${VORBISENC_LIBRARY}" "${VORBIS_LIBRARY}" "${OGG_LIBRARY}")
set_target_properties(ovcm_ffmpeg_bridge PROPERTIES
  POSITION_INDEPENDENT_CODE ON)

include(CTest)
if(BUILD_TESTING)
  add_executable(bridge_roundtrip bridge_roundtrip.cpp)
  target_compile_features(bridge_roundtrip PRIVATE cxx_std_17)
  target_include_directories(bridge_roundtrip PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../mf-transform/include"
    "${OGG_INCLUDE_DIR}"
    "${VORBIS_INCLUDE_DIR}")
  target_link_libraries(bridge_roundtrip PRIVATE ovcm_ffmpeg_bridge)
  add_test(NAME bridge_roundtrip COMMAND bridge_roundtrip)
endif()
