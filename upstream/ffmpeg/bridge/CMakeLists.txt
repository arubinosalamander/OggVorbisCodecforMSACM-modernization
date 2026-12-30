cmake_minimum_required(VERSION 3.20)
project(ovcm_ffmpeg_bridge LANGUAGES C CXX)

option(OVCM_USE_UPSTREAM_LIBS "Link against the vendored current upstream libogg/libvorbis targets" OFF)
set(OGG_SOURCE_DIR "" CACHE PATH "Bundled Ogg RC3 source tree")
set(VORBIS_SOURCE_DIR "" CACHE PATH "Bundled Vorbis RC3 source tree")
if(OVCM_USE_UPSTREAM_LIBS)
  if(NOT TARGET Ogg::ogg OR NOT TARGET Vorbis::vorbisenc)
    message(FATAL_ERROR "OVCM_USE_UPSTREAM_LIBS requires upstream/libogg and upstream/libvorbis to be added first")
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
