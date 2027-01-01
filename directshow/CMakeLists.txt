cmake_minimum_required(VERSION 3.20)
project(vorbis_directshow LANGUAGES C CXX)
if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "The DirectShow filter currently targets Windows x64 only")
endif()
set(OGG_SOURCE_DIR "" CACHE PATH "Bundled RC3 libogg source tree")
set(VORBIS_SOURCE_DIR "" CACHE PATH "Bundled RC3 libvorbis source tree")
option(OVCM_MODE3_USE_DYNAMIC_HEADERS
  "Generate Mode 3 setup headers with the linked RC3 Vorbis encoder instead of the fixed RC3 dump.inl table" OFF)
if(OVCM_MODE3_USE_DYNAMIC_HEADERS)
  set(OVCM_MODE3_USE_DYNAMIC_HEADERS_VALUE 1)
else()
  set(OVCM_MODE3_USE_DYNAMIC_HEADERS_VALUE 0)
endif()
set(DIRECTSHOW_BASECLASSES_SOURCE_DIR "" CACHE PATH "Microsoft DirectShow BaseClasses source directory")
set(DIRECTSHOW_BASECLASSES_INCLUDE_DIR "" CACHE PATH "Directory containing streams.h")
set(DIRECTSHOW_BASECLASSES_LIBRARY "" CACHE FILEPATH "Path to the x64 strmbase.lib")
if(DIRECTSHOW_BASECLASSES_SOURCE_DIR)
  if(NOT EXISTS "${DIRECTSHOW_BASECLASSES_SOURCE_DIR}/streams.h")
    message(FATAL_ERROR "DIRECTSHOW_BASECLASSES_SOURCE_DIR must contain streams.h")
  endif()
  set(baseclasses_sources
    amextra.cpp amfilter.cpp amvideo.cpp arithutil.cpp combase.cpp cprop.cpp
    ctlutil.cpp ddmm.cpp dllentry.cpp dllsetup.cpp mtype.cpp outputq.cpp
    perflog.cpp pstream.cpp pullpin.cpp refclock.cpp renbase.cpp schedule.cpp
    seekpt.cpp source.cpp strmctl.cpp sysclock.cpp transfrm.cpp transip.cpp
    videoctl.cpp vtrans.cpp winctrl.cpp winutil.cpp wxdebug.cpp wxlist.cpp wxutil.cpp)
  list(TRANSFORM baseclasses_sources PREPEND "${DIRECTSHOW_BASECLASSES_SOURCE_DIR}/")
  add_library(directshow_baseclasses STATIC ${baseclasses_sources})
  target_include_directories(directshow_baseclasses PUBLIC "${DIRECTSHOW_BASECLASSES_SOURCE_DIR}")
  target_compile_definitions(directshow_baseclasses PRIVATE _LIB WIN32_LEAN_AND_MEAN UNICODE _UNICODE _CRT_SECURE_NO_WARNINGS)
  target_link_libraries(directshow_baseclasses PUBLIC strmiids)
  set(DIRECTSHOW_BASECLASSES_INCLUDE_DIR "${DIRECTSHOW_BASECLASSES_SOURCE_DIR}")
  set(DIRECTSHOW_BASECLASSES_LIBRARY directshow_baseclasses)
endif()
if(NOT EXISTS "${DIRECTSHOW_BASECLASSES_INCLUDE_DIR}/streams.h")
  message(FATAL_ERROR "Set DIRECTSHOW_BASECLASSES_SOURCE_DIR or DIRECTSHOW_BASECLASSES_INCLUDE_DIR")
endif()
if(NOT DIRECTSHOW_BASECLASSES_LIBRARY)
  message(FATAL_ERROR "Set DIRECTSHOW_BASECLASSES_LIBRARY to an x64 strmbase.lib")
endif()
if(NOT DIRECTSHOW_BASECLASSES_SOURCE_DIR AND NOT EXISTS "${DIRECTSHOW_BASECLASSES_LIBRARY}")
  message(FATAL_ERROR "The configured DirectShow BaseClasses library does not exist")
endif()
if(NOT OGG_SOURCE_DIR OR NOT VORBIS_SOURCE_DIR)
  message(FATAL_ERROR "Set OGG_SOURCE_DIR and VORBIS_SOURCE_DIR to the bundled RC3 sources")
endif()
include(../mf-transform/cmake/rc3.cmake)
include(../mf-transform/cmake/mode3_fixed_headers.cmake)
add_library(vorbis_dshow SHARED src/filter.cpp src/dll.cpp src/vorbis_dshow.def)
target_compile_features(vorbis_dshow PRIVATE cxx_std_17)
target_compile_definitions(vorbis_dshow PRIVATE
  WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE
  OVCM_MODE3_USE_DYNAMIC_HEADERS=${OVCM_MODE3_USE_DYNAMIC_HEADERS_VALUE})
target_include_directories(vorbis_dshow PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../mf-transform/include"
  "${OGG_SOURCE_DIR}/include" "${VORBIS_SOURCE_DIR}/include"
  "${DIRECTSHOW_BASECLASSES_INCLUDE_DIR}")
target_link_libraries(vorbis_dshow PRIVATE "${DIRECTSHOW_BASECLASSES_LIBRARY}" vorbisenc_rc3 vorbis_rc3 ogg_rc3 strmiids quartz winmm ole32 oleaut32 uuid advapi32)
if(MSVC)
  target_compile_options(vorbis_dshow PRIVATE /W4 /EHsc)
endif()
set_target_properties(vorbis_dshow PROPERTIES OUTPUT_NAME "vorbis_dshow")

# The ASC_S build is a separate COM filter with its own CLSID and DLL. The
# baseline target above remains byte-for-byte configured as the default filter.
add_library(vorbis_dshow_asc_s SHARED src/filter.cpp src/dll.cpp src/vorbis_dshow_asc_s.def)
target_compile_features(vorbis_dshow_asc_s PRIVATE cxx_std_17)
target_compile_definitions(vorbis_dshow_asc_s PRIVATE
  WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE OVCM_ASC_S_VARIANT=1
  OVCM_MODE3_USE_DYNAMIC_HEADERS=${OVCM_MODE3_USE_DYNAMIC_HEADERS_VALUE})
target_include_directories(vorbis_dshow_asc_s PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/../mf-transform/include"
  "${OGG_SOURCE_DIR}/include" "${VORBIS_SOURCE_DIR}/include"
  "${DIRECTSHOW_BASECLASSES_INCLUDE_DIR}")
target_link_libraries(vorbis_dshow_asc_s PRIVATE
  "${DIRECTSHOW_BASECLASSES_LIBRARY}" vorbisenc_rc3 vorbis_rc3 ogg_rc3
  strmiids quartz winmm ole32 oleaut32 uuid advapi32)
if(MSVC)
  target_compile_options(vorbis_dshow_asc_s PRIVATE /W4 /EHsc)
endif()
set_target_properties(vorbis_dshow_asc_s PROPERTIES OUTPUT_NAME "vorbis_dshow_asc_s")


include(CTest)
if(BUILD_TESTING)
  add_executable(directshow_com_smoke tests/com_smoke.cpp)
  target_compile_features(directshow_com_smoke PRIVATE cxx_std_17)
  target_compile_definitions(directshow_com_smoke PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
  target_link_libraries(directshow_com_smoke PRIVATE strmiids ole32)
  add_test(NAME directshow_com_smoke COMMAND directshow_com_smoke)
  add_executable(directshow_graph_seek_asc_s tests/graph_seek.cpp)
  target_compile_features(directshow_graph_seek_asc_s PRIVATE cxx_std_17)
  target_compile_definitions(directshow_graph_seek_asc_s PRIVATE
    WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE OVCM_ASC_S_TEST_VARIANT=1)
  target_include_directories(directshow_graph_seek_asc_s PRIVATE "${DIRECTSHOW_BASECLASSES_INCLUDE_DIR}")
  target_link_libraries(directshow_graph_seek_asc_s PRIVATE
    "${DIRECTSHOW_BASECLASSES_LIBRARY}" strmiids quartz winmm ole32 oleaut32 uuid)
  add_executable(directshow_graph_seek tests/graph_seek.cpp)
  target_compile_features(directshow_graph_seek PRIVATE cxx_std_17)
  target_compile_definitions(directshow_graph_seek PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
  target_include_directories(directshow_graph_seek PRIVATE "${DIRECTSHOW_BASECLASSES_INCLUDE_DIR}")
  target_link_libraries(directshow_graph_seek PRIVATE "${DIRECTSHOW_BASECLASSES_LIBRARY}" strmiids quartz winmm ole32 oleaut32 uuid)
  # AVI tests consume the immutable corpus. The 674f Mode 1 AVI fixture
  # begins at Ogg page sequence 2 and omits the original in-band BOS/header
  # pages; the legacy ACM decoder cannot initialize from that file. The
  # MFT fixture test asserts this rejection explicitly. Mode 1 WAVE coverage
  # remains enabled because its stream begins with BOS.
  # WAVE tests compare normalized seek copies and canonical files against PCM.
  # Build a private, normalized AVI corpus for DirectShow graph tests.
  # Mode 2 stores setup pages in WAVEFORMATEX; Mode 3 stores compact setup
  # metadata. Their duplicate in-band BOS pages are moved to unindexed JUNK.
  # This prevents header bytes from distorting AVI's approximate VBR byte-clock
  # without changing the committed test-data corpus or product inputs.
  find_package(Python3 COMPONENTS Interpreter REQUIRED)
  set(OVCM_TEST_DATA_ROOT "${CMAKE_CURRENT_BINARY_DIR}/ovcm-test-data")
  file(MAKE_DIRECTORY "${OVCM_TEST_DATA_ROOT}/avi" "${OVCM_TEST_DATA_ROOT}/wav")
  foreach(tag 674f 6750 6751 676f 6770 6771)
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/../test-data/avi/ovcm-${tag}.avi"
                   "${OVCM_TEST_DATA_ROOT}/avi/ovcm-${tag}.avi" COPYONLY)
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/../test-data/wav/ovcm-${tag}.wav"
                   "${OVCM_TEST_DATA_ROOT}/wav/ovcm-${tag}.wav" COPYONLY)
  endforeach()
  execute_process(
    COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/../test-data/tools/repair_avi_corpus.py"
            "${OVCM_TEST_DATA_ROOT}"
    RESULT_VARIABLE OVCM_AVI_NORMALIZE_RESULT)
  if(NOT OVCM_AVI_NORMALIZE_RESULT EQUAL 0)
    message(FATAL_ERROR "Could not normalize the private DirectShow AVI test corpus")
  endif()
  set(OVCM_TEST_DATA_DIR "${OVCM_TEST_DATA_ROOT}/avi")
  foreach(tag 6750 6751 676f 6770 6771)
    add_test(NAME directshow_graph_seek_${tag}
      COMMAND directshow_graph_seek "${OVCM_TEST_DATA_DIR}/ovcm-${tag}.avi" "0x${tag}")
    set_tests_properties(directshow_graph_seek_${tag} PROPERTIES TIMEOUT 120)
  endforeach()

  # Exercise 674f through the real AVI Splitter path. Decoder rejection is
  # expected when the splitter omits in-band BOS and Vorbis headers.
  add_test(NAME directshow_mode1_avi_input_probe
    COMMAND directshow_graph_seek "${OVCM_TEST_DATA_DIR}/ovcm-674f.avi" "0x674f")
  set_tests_properties(directshow_mode1_avi_input_probe
    PROPERTIES TIMEOUT 120 WILL_FAIL TRUE)

  # The canonical 674f AVI retains Mode-1 BOS/header pages as unindexed JUNK.
  # Build a separate fixture that restores those exact pages to indexed audio.
  set(OVCM_MODE1_RESTORED_AVI "${CMAKE_CURRENT_BINARY_DIR}/mode1-restored/ovcm-674f-restored.avi")
  add_test(NAME directshow_prepare_mode1_avi
    COMMAND "${Python3_EXECUTABLE}"
      "${CMAKE_CURRENT_SOURCE_DIR}/../test-data/tools/restore_mode1_avi_headers.py"
      "${OVCM_TEST_DATA_DIR}/ovcm-674f.avi"
      "${OVCM_MODE1_RESTORED_AVI}")
  set_tests_properties(directshow_prepare_mode1_avi
    PROPERTIES FIXTURES_SETUP OVCM_MODE1_RESTORED_AVI TIMEOUT 30)
  add_test(NAME directshow_graph_seek_674f_restored
    COMMAND directshow_graph_seek "${OVCM_MODE1_RESTORED_AVI}" "0x674f" "--diagnostic-segment-stop")
  set_tests_properties(directshow_graph_seek_674f_restored
    PROPERTIES FIXTURES_REQUIRED OVCM_MODE1_RESTORED_AVI TIMEOUT 120)
  add_test(NAME directshow_graph_seek_674f_restored_asc_s
    COMMAND directshow_graph_seek_asc_s "${OVCM_MODE1_RESTORED_AVI}" "0x674f" "--diagnostic-segment-stop")
  set_tests_properties(directshow_graph_seek_674f_restored_asc_s
    PROPERTIES FIXTURES_REQUIRED OVCM_MODE1_RESTORED_AVI TIMEOUT 120)
  foreach(tag 6750 6751 676f 6770 6771)
    add_test(NAME directshow_graph_av_sync_${tag}
      COMMAND directshow_graph_seek "${OVCM_TEST_DATA_DIR}/ovcm-${tag}.avi" "0x${tag}" --av-sync)
    set_tests_properties(directshow_graph_av_sync_${tag} PROPERTIES TIMEOUT 120)
  endforeach()
  set(OVCM_TEST_WAV_DIR "${CMAKE_CURRENT_BINARY_DIR}/wav-seek-normalized")
  set(OVCM_TEST_WAV_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../test-data/wav")
  set(OVCM_TEST_WAV_BLOCKALIGN_DIR "${CMAKE_CURRENT_BINARY_DIR}/wav-seek-blockalign-zero")
  foreach(tag 674f 6750 6751 676f 6770 6771)
    add_test(NAME directshow_graph_seek_wav_${tag}
      COMMAND directshow_graph_seek "${OVCM_TEST_WAV_DIR}/ovcm-${tag}.wav" "0x${tag}" --wav)
    set_tests_properties(directshow_graph_seek_wav_${tag} PROPERTIES TIMEOUT 120)
    add_test(NAME directshow_graph_decode_wav_original_${tag}
      COMMAND directshow_graph_seek "${OVCM_TEST_WAV_SOURCE_DIR}/ovcm-${tag}.wav" "0x${tag}" --wav-decode-only
        --reference "${OVCM_TEST_WAV_SOURCE_DIR}/input.wav")
    set_tests_properties(directshow_graph_decode_wav_original_${tag} PROPERTIES TIMEOUT 120)
    # A zero nBlockAlign is an intentionally malformed WAVE header. The
    # stock WAVE Parser is expected to reject it before graph connection.
    add_test(NAME directshow_graph_decode_wav_blockalign_zero_${tag}
      COMMAND directshow_graph_seek "${OVCM_TEST_WAV_BLOCKALIGN_DIR}/ovcm-${tag}.wav" "0x${tag}" --wav-decode-only
        --reference "${OVCM_TEST_WAV_SOURCE_DIR}/input.wav")
    set_tests_properties(directshow_graph_decode_wav_blockalign_zero_${tag}
      PROPERTIES TIMEOUT 120 WILL_FAIL TRUE)
  endforeach()

  # The ASC_S executable uses the same valid AVI corpus subset. The
  # malformed 674f AVI is excluded for the same missing-BOS reason above;
  # all six WAVE fixtures remain covered below.
  # Run the same 674f AVI input probe against the ASC_S filter variant.
  add_test(NAME directshow_mode1_avi_input_probe_asc_s
    COMMAND directshow_graph_seek_asc_s "${OVCM_TEST_DATA_DIR}/ovcm-674f.avi" "0x674f")
  set_tests_properties(directshow_mode1_avi_input_probe_asc_s
    PROPERTIES TIMEOUT 120 WILL_FAIL TRUE)
  foreach(tag 6750 6751 676f 6770 6771)
    add_test(NAME directshow_graph_seek_asc_s_${tag}
      COMMAND directshow_graph_seek_asc_s "${OVCM_TEST_DATA_DIR}/ovcm-${tag}.avi" "0x${tag}")
    set_tests_properties(directshow_graph_seek_asc_s_${tag} PROPERTIES TIMEOUT 120)
    add_test(NAME directshow_graph_av_sync_asc_s_${tag}
      COMMAND directshow_graph_seek_asc_s "${OVCM_TEST_DATA_DIR}/ovcm-${tag}.avi" "0x${tag}" --av-sync)
    set_tests_properties(directshow_graph_av_sync_asc_s_${tag} PROPERTIES TIMEOUT 120)
    add_test(NAME directshow_graph_seek_wav_asc_s_${tag}
      COMMAND directshow_graph_seek_asc_s "${OVCM_TEST_WAV_DIR}/ovcm-${tag}.wav" "0x${tag}" --wav)
    set_tests_properties(directshow_graph_seek_wav_asc_s_${tag} PROPERTIES TIMEOUT 120)
    add_test(NAME directshow_graph_decode_wav_original_asc_s_${tag}
      COMMAND directshow_graph_seek_asc_s "${OVCM_TEST_WAV_SOURCE_DIR}/ovcm-${tag}.wav" "0x${tag}" --wav-decode-only
        --reference "${OVCM_TEST_WAV_SOURCE_DIR}/input.wav")
    set_tests_properties(directshow_graph_decode_wav_original_asc_s_${tag} PROPERTIES TIMEOUT 120)
    add_test(NAME directshow_graph_decode_wav_blockalign_zero_asc_s_${tag}
      COMMAND directshow_graph_seek_asc_s "${OVCM_TEST_WAV_BLOCKALIGN_DIR}/ovcm-${tag}.wav" "0x${tag}" --wav-decode-only
        --reference "${OVCM_TEST_WAV_SOURCE_DIR}/input.wav")
    set_tests_properties(directshow_graph_decode_wav_blockalign_zero_asc_s_${tag}
      PROPERTIES TIMEOUT 120 WILL_FAIL TRUE)
  endforeach()
endif()
