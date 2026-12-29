cmake_minimum_required(VERSION 3.20)
project(ovcm_ffmpeg_bridge LANGUAGES C CXX)

set(OGG_SOURCE_DIR "" CACHE PATH "Bundled Ogg RC3 source tree")
set(VORBIS_SOURCE_DIR "" CACHE PATH "Bundled Vorbis RC3 source tree")
option(OVCM_ENABLE_LEGACY_MODE3_FIXED_HEADERS
  "Allow the bridge decoder to use embedded legacy Mode 3 fixed-header compatibility data" OFF)
if(NOT OGG_SOURCE_DIR OR NOT VORBIS_SOURCE_DIR)
  message(FATAL_ERROR "Set OGG_SOURCE_DIR and VORBIS_SOURCE_DIR to the bundled RC3 source trees")
endif()

include("${CMAKE_CURRENT_SOURCE_DIR}/../../mf-transform/cmake/rc3.cmake")

# The bridge is shared; its bundled static RC3 objects must be position-independent.
set_target_properties(ogg_rc3 vorbis_rc3 vorbisenc_rc3 PROPERTIES
  POSITION_INDEPENDENT_CODE ON)

add_library(ovcm_ffmpeg_bridge SHARED ovcm_ffmpeg_bridge.cpp)
target_compile_features(ovcm_ffmpeg_bridge PUBLIC cxx_std_17)
target_compile_definitions(ovcm_ffmpeg_bridge PRIVATE
  OVCM_FFMPEG_BRIDGE_SHARED OVCM_FFMPEG_BRIDGE_BUILD)
if(OVCM_ENABLE_LEGACY_MODE3_FIXED_HEADERS)
  target_compile_definitions(ovcm_ffmpeg_bridge PRIVATE
    OVCM_ENABLE_LEGACY_MODE3_FIXED_HEADERS=1)
endif()
target_include_directories(ovcm_ffmpeg_bridge
  PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}"
  PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../mf-transform/include"
    "${OGG_INCLUDE_DIR}"
    "${VORBIS_INCLUDE_DIR}")
target_link_libraries(ovcm_ffmpeg_bridge
  PRIVATE vorbisenc_rc3 vorbis_rc3 ogg_rc3)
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
