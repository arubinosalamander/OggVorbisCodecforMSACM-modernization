cmake_minimum_required(VERSION 3.20)
project(vorbis_mf_transform LANGUAGES C CXX)
if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "Windows x64 required")
endif()
set(OGG_SOURCE_DIR "" CACHE PATH "RC3 libogg source tree")
set(VORBIS_SOURCE_DIR "" CACHE PATH "RC3 libvorbis source tree")
option(OVCM_ENABLE_LEGACY_MODE3_FIXED_HEADERS
  "Allow the product decoder to use the embedded legacy Mode 3 fixed-header compatibility data" OFF)
if(OVCM_ENABLE_LEGACY_MODE3_FIXED_HEADERS)
  add_compile_definitions(OVCM_ENABLE_LEGACY_MODE3_FIXED_HEADERS=1)
endif()
if(OGG_SOURCE_DIR AND VORBIS_SOURCE_DIR)
  include(cmake/rc3.cmake)
  set(OGG_INCLUDE_DIR "${OGG_SOURCE_DIR}/include")
  set(VORBIS_INCLUDE_DIR "${VORBIS_SOURCE_DIR}/include")
  set(OGG_LIBRARY ogg_rc3)
  set(VORBIS_LIBRARY vorbis_rc3)
  set(VORBISENC_LIBRARY vorbisenc_rc3)
else()
set(OGG_ROOT "" CACHE PATH "libogg 1.0rc3 installation prefix")
set(VORBIS_ROOT "" CACHE PATH "libvorbis 1.0rc3 installation prefix")
find_path(OGG_INCLUDE_DIR ogg/ogg.h HINTS "${OGG_ROOT}/include" REQUIRED)
find_path(VORBIS_INCLUDE_DIR vorbis/codec.h HINTS "${VORBIS_ROOT}/include" REQUIRED)
find_library(OGG_LIBRARY NAMES ogg libogg HINTS "${OGG_ROOT}/lib" REQUIRED)
find_library(VORBIS_LIBRARY NAMES vorbis libvorbis HINTS "${VORBIS_ROOT}/lib" REQUIRED)
find_library(VORBISENC_LIBRARY NAMES vorbisenc libvorbisenc HINTS "${VORBIS_ROOT}/lib" REQUIRED)
endif()
add_library(vorbis_mf SHARED src/module.cpp src/register.cpp src/vorbis_mf.def)
target_compile_features(vorbis_mf PRIVATE cxx_std_17)
target_compile_definitions(vorbis_mf PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
target_include_directories(vorbis_mf PRIVATE include "${OGG_INCLUDE_DIR}" "${VORBIS_INCLUDE_DIR}")
target_link_libraries(vorbis_mf PRIVATE "${VORBISENC_LIBRARY}" "${VORBIS_LIBRARY}" "${OGG_LIBRARY}" mfplat mfuuid ole32 advapi32)
if(MSVC)
  target_compile_options(vorbis_mf PRIVATE /W4 /EHsc)
endif()

# C ABI boundary for an in-tree FFmpeg codec adapter. The bridge deliberately
# reuses the existing RC3-era OVCM-M encoder/decoder implementation.
add_library(ovcm_ffmpeg_bridge SHARED ../ffmpeg/bridge/ovcm_ffmpeg_bridge.cpp)
target_compile_features(ovcm_ffmpeg_bridge PUBLIC cxx_std_17)
target_compile_definitions(ovcm_ffmpeg_bridge PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN OVCM_FFMPEG_BRIDGE_SHARED OVCM_FFMPEG_BRIDGE_BUILD)
target_include_directories(ovcm_ffmpeg_bridge
  PUBLIC ../ffmpeg/bridge
  PRIVATE include "${OGG_INCLUDE_DIR}" "${VORBIS_INCLUDE_DIR}")
target_link_libraries(ovcm_ffmpeg_bridge
  PRIVATE "${VORBISENC_LIBRARY}" "${VORBIS_LIBRARY}" "${OGG_LIBRARY}")
if(MSVC)
  target_compile_options(ovcm_ffmpeg_bridge PRIVATE /W4 /EHsc)
endif()

include(CTest)
if(BUILD_TESTING)
  add_executable(codec_roundtrip tests/roundtrip.cpp)
  target_compile_features(codec_roundtrip PRIVATE cxx_std_17)
  target_compile_definitions(codec_roundtrip PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
  target_include_directories(codec_roundtrip PRIVATE include "${OGG_INCLUDE_DIR}" "${VORBIS_INCLUDE_DIR}")
  target_link_libraries(codec_roundtrip PRIVATE "${VORBISENC_LIBRARY}" "${VORBIS_LIBRARY}" "${OGG_LIBRARY}")
  add_test(NAME codec_roundtrip COMMAND codec_roundtrip)

  # Generate the original ACM Mode 2/2+ header pages as test-only reference
  # data. The shipped product continues to reconstruct Mode 3 headers without
  # embedding or consulting this legacy table.
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  set(MODE3_REFERENCE_DIR "${CMAKE_CURRENT_BINARY_DIR}/mode3-reference")
  set(MODE3_REFERENCE_HEADER "${MODE3_REFERENCE_DIR}/mode3_reference_table.h")
  add_custom_command(
    OUTPUT "${MODE3_REFERENCE_HEADER}"
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../experiments/mf-transform/tools/generate_mode3_header_table.py"
      --input "${CMAKE_CURRENT_SOURCE_DIR}/../src/vorbisacm/dump.inl"
      --output "${MODE3_REFERENCE_HEADER}"
    DEPENDS
      "${CMAKE_CURRENT_SOURCE_DIR}/../experiments/mf-transform/tools/generate_mode3_header_table.py"
      "${CMAKE_CURRENT_SOURCE_DIR}/../src/vorbisacm/dump.inl"
    VERBATIM)
  add_executable(mode3_product_profile_compare tests/mode3_product_profile_compare.cpp
    "${MODE3_REFERENCE_HEADER}")
  target_compile_features(mode3_product_profile_compare PRIVATE cxx_std_17)
  target_compile_definitions(mode3_product_profile_compare PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
  target_include_directories(mode3_product_profile_compare PRIVATE
    include "${MODE3_REFERENCE_DIR}" "${OGG_INCLUDE_DIR}" "${VORBIS_INCLUDE_DIR}")
  target_link_libraries(mode3_product_profile_compare PRIVATE
    "${VORBISENC_LIBRARY}" "${VORBIS_LIBRARY}" "${OGG_LIBRARY}")
  add_test(NAME mode3_product_profile_compare COMMAND mode3_product_profile_compare)
  set_tests_properties(mode3_product_profile_compare PROPERTIES
    TIMEOUT 300 LABELS "codec;mode3;all-profiles;legacy-reference;pcm-fidelity")
  add_executable(mode3_default_decode_probe tests/mode3_default_decode_probe.cpp)
  target_compile_features(mode3_default_decode_probe PRIVATE cxx_std_17)
  target_compile_definitions(mode3_default_decode_probe PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
  target_include_directories(mode3_default_decode_probe PRIVATE include "${OGG_INCLUDE_DIR}" "${VORBIS_INCLUDE_DIR}")
  target_link_libraries(mode3_default_decode_probe PRIVATE "${VORBISENC_LIBRARY}" "${VORBIS_LIBRARY}" "${OGG_LIBRARY}")
  foreach(tag 6751 6771)
    add_test(NAME mode3_default_decode_${tag}
      COMMAND mode3_default_decode_probe
        "${CMAKE_CURRENT_SOURCE_DIR}/../test-data/wav/ovcm-${tag}.wav"
        "${CMAKE_CURRENT_SOURCE_DIR}/../test-data/wav/input.wav")
    set_tests_properties(mode3_default_decode_${tag} PROPERTIES TIMEOUT 120 LABELS "codec;mode3;pcm-fidelity;no-fixed-headers")
  endforeach()
  add_executable(ffmpeg_bridge_roundtrip ../ffmpeg/bridge/bridge_roundtrip.cpp)
  target_compile_features(ffmpeg_bridge_roundtrip PRIVATE cxx_std_17)
  target_compile_definitions(ffmpeg_bridge_roundtrip PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
  target_include_directories(ffmpeg_bridge_roundtrip PRIVATE
    ../ffmpeg/bridge include "${OGG_INCLUDE_DIR}" "${VORBIS_INCLUDE_DIR}")
  target_link_libraries(ffmpeg_bridge_roundtrip PRIVATE ovcm_ffmpeg_bridge)
  add_test(NAME ffmpeg_bridge_roundtrip COMMAND ffmpeg_bridge_roundtrip)
  set_tests_properties(ffmpeg_bridge_roundtrip PROPERTIES
    TIMEOUT 120 LABELS "codec;bridge;seek")
  set_tests_properties(codec_roundtrip PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/..")
  add_executable(mft_host tests/mft_host.cpp)
  target_compile_features(mft_host PRIVATE cxx_std_17)
  target_compile_definitions(mft_host PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
  target_include_directories(mft_host PRIVATE include)
  target_link_libraries(mft_host PRIVATE mfplat mfuuid ole32)
  add_dependencies(mft_host vorbis_mf)
  add_test(NAME mft_host COMMAND mft_host $<TARGET_FILE:vorbis_mf> "${CMAKE_CURRENT_SOURCE_DIR}/../test-data/wav/input.wav")
endif()

add_executable(vorbis_cli tests/interop_wav.cpp)
set_target_properties(vorbis_cli PROPERTIES OUTPUT_NAME vorbis)
target_compile_features(vorbis_cli PRIVATE cxx_std_17)
target_compile_definitions(vorbis_cli PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
target_include_directories(vorbis_cli PRIVATE include "${OGG_INCLUDE_DIR}" "${VORBIS_INCLUDE_DIR}")
target_link_libraries(vorbis_cli PRIVATE "${VORBISENC_LIBRARY}" "${VORBIS_LIBRARY}" "${OGG_LIBRARY}")
add_test(NAME vorbis_cli_help COMMAND vorbis_cli --help)

# Keep the historical utility filename as an identical compatibility build.
add_executable(interop_wav tests/interop_wav.cpp)
target_compile_features(interop_wav PRIVATE cxx_std_17)
target_compile_definitions(interop_wav PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
target_include_directories(interop_wav PRIVATE include "${OGG_INCLUDE_DIR}" "${VORBIS_INCLUDE_DIR}")
target_link_libraries(interop_wav PRIVATE "${VORBISENC_LIBRARY}" "${VORBIS_LIBRARY}" "${OGG_LIBRARY}")

# Keep the Mode 3 all-profile reference regression in the product CI path.
