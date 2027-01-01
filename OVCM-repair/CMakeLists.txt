cmake_minimum_required(VERSION 3.20)
project(ovcm_repair LANGUAGES CXX)

option(OVCM_REPAIR_BUILD_TESTS "Build Repair core tests" ON)
option(OVCM_REPAIR_ENABLE_MODE3_RC3_TABLE
       "Generate and load the preserved product RC3 Mode 3 profile table" OFF)
option(OVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE
       "Build vendored upstream libvorbis and generate its 88 Mode 3 profiles" OFF)

get_filename_component(OVCM_REPAIR_REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)

# Low-level format modules are separate targets so their dependencies
# remain explicit and each responsibility can be tested independently.
set(OVCM_COMMON_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/common")
function(ovcm_configure_common_target target)
    target_compile_features(${target} PUBLIC cxx_std_17)
    target_include_directories(${target} PUBLIC "${OVCM_COMMON_INCLUDE_DIR}")
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
    endif()
endfunction()

add_library(ovcm_common_riff common/riff/riff.cpp)
ovcm_configure_common_target(ovcm_common_riff)

add_library(ovcm_common_ogg common/ogg/ogg.cpp)
ovcm_configure_common_target(ovcm_common_ogg)

add_library(ovcm_common_vorbis common/vorbis/vorbis.cpp)
ovcm_configure_common_target(ovcm_common_vorbis)
target_link_libraries(ovcm_common_vorbis PUBLIC ovcm_common_ogg)

add_library(ovcm_common_mode2 common/mode2/mode2.cpp)
ovcm_configure_common_target(ovcm_common_mode2)
target_link_libraries(ovcm_common_mode2 PUBLIC
    ovcm_common_riff ovcm_common_ogg ovcm_common_vorbis)

add_library(ovcm_common_file common/file/repair_io.cpp)
ovcm_configure_common_target(ovcm_common_file)
target_include_directories(ovcm_common_file PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/common/file")
target_link_libraries(ovcm_common_file PUBLIC ovcm_common_mode2 ovcm_common_vorbis)

add_library(ovcm_common_profile_bundle common/profile/profile_bundle_set.cpp)
ovcm_configure_common_target(ovcm_common_profile_bundle)
target_link_libraries(ovcm_common_profile_bundle PUBLIC ovcm_common_vorbis)

add_library(ovcm_repair_common INTERFACE)
target_include_directories(ovcm_repair_common INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/common"
    "${CMAKE_CURRENT_SOURCE_DIR}/common/file"
    "${CMAKE_CURRENT_SOURCE_DIR}/common/mode2")
target_link_libraries(ovcm_repair_common INTERFACE
    ovcm_common_file ovcm_common_mode2 ovcm_common_vorbis
    ovcm_common_ogg ovcm_common_riff ovcm_common_profile_bundle)

add_library(ovcm_common_mode1 common/mode1/mode1_wave.cpp)
ovcm_configure_common_target(ovcm_common_mode1)
target_link_libraries(ovcm_common_mode1 PUBLIC ovcm_repair_common)

add_library(ovcm_common_mode3 common/mode3/mode3_wave.cpp)
ovcm_configure_common_target(ovcm_common_mode3)
target_link_libraries(ovcm_common_mode3 PUBLIC ovcm_repair_common)

add_library(ovcm_repair_mode1
    mode1-repair/avi_repair.cpp
    mode1-repair/mode1_repair_io.cpp
    mode1-repair/mode1_cli.cpp)
target_compile_features(ovcm_repair_mode1 PUBLIC cxx_std_17)
target_include_directories(ovcm_repair_mode1 PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/common" "${CMAKE_CURRENT_SOURCE_DIR}/common/file" "${CMAKE_CURRENT_SOURCE_DIR}/mode1-repair")
target_link_libraries(ovcm_repair_mode1 PUBLIC ovcm_repair_common ovcm_common_mode1)
if(MSVC)
    target_compile_options(ovcm_repair_mode1 PRIVATE /W4 /permissive-)
else()
    target_compile_options(ovcm_repair_mode1 PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endif()

add_library(ovcm_repair_mode3_profile_catalog
    mode3-repair/mode3_profile_catalog.cpp)
target_compile_features(ovcm_repair_mode3_profile_catalog PUBLIC cxx_std_17)
target_include_directories(ovcm_repair_mode3_profile_catalog PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/common"
    "${CMAKE_CURRENT_SOURCE_DIR}/mode3-repair")
target_link_libraries(ovcm_repair_mode3_profile_catalog PUBLIC ovcm_repair_common)
if(MSVC)
    target_compile_options(ovcm_repair_mode3_profile_catalog PRIVATE /W4 /permissive-)
else()
    target_compile_options(ovcm_repair_mode3_profile_catalog PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endif()

add_library(ovcm_repair_mode3
    mode3-repair/mode3_wave.cpp
    mode3-repair/mode3_io.cpp
    mode3-repair/mode3_cli.cpp)
target_compile_features(ovcm_repair_mode3 PUBLIC cxx_std_17)
target_include_directories(ovcm_repair_mode3 PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/common"
    "${CMAKE_CURRENT_SOURCE_DIR}/common/file"
    "${CMAKE_CURRENT_SOURCE_DIR}/mode3-repair")
target_link_libraries(ovcm_repair_mode3 PUBLIC
    ovcm_repair_common ovcm_repair_mode3_profile_catalog ovcm_common_mode3)

if(OVCM_REPAIR_ENABLE_MODE3_RC3_TABLE)
    find_package(Python3 3.9 COMPONENTS Interpreter REQUIRED)
    set(OVCM_REPAIR_MODE3_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated-mode3")
    file(MAKE_DIRECTORY "${OVCM_REPAIR_MODE3_GENERATED_DIR}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        "${OVCM_REPAIR_REPO_ROOT}/src/vorbisacm/dump.inl"
        "${OVCM_REPAIR_REPO_ROOT}/experiments/mf-transform/tools/generate_mode3_header_table.py")
    execute_process(
        COMMAND "${Python3_EXECUTABLE}"
            "${OVCM_REPAIR_REPO_ROOT}/experiments/mf-transform/tools/generate_mode3_header_table.py"
            --input "${OVCM_REPAIR_REPO_ROOT}/src/vorbisacm/dump.inl"
            --output "${OVCM_REPAIR_MODE3_GENERATED_DIR}/legacy_mode3_headers_generated.h"
        RESULT_VARIABLE OVCM_REPAIR_MODE3_GENERATOR_RESULT
        OUTPUT_VARIABLE OVCM_REPAIR_MODE3_GENERATOR_OUTPUT
        ERROR_VARIABLE OVCM_REPAIR_MODE3_GENERATOR_ERROR)
    if(NOT OVCM_REPAIR_MODE3_GENERATOR_RESULT EQUAL 0)
        message(FATAL_ERROR
            "Could not generate the preserved RC3 Mode 3 table:
"
            "${OVCM_REPAIR_MODE3_GENERATOR_OUTPUT}
${OVCM_REPAIR_MODE3_GENERATOR_ERROR}")
    endif()
    target_sources(ovcm_repair_mode3_profile_catalog PRIVATE
        mode3-repair/mode3_profile_tables_rc3.cpp)
    target_include_directories(ovcm_repair_mode3_profile_catalog PRIVATE
        "${OVCM_REPAIR_MODE3_GENERATED_DIR}")
    target_compile_definitions(ovcm_repair_mode3_profile_catalog PUBLIC
        OVCM_REPAIR_ENABLE_MODE3_RC3_TABLE=1)
endif()

if(OVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE)
    enable_language(C)
    get_filename_component(OVCM_REPAIR_REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        "${OVCM_REPAIR_REPO_ROOT}/upstream/libvorbis/configure.ac"
        "${OVCM_REPAIR_REPO_ROOT}/upstream/mf-transform/tools/generate_mode3_upstream_header_table.cpp")
    get_property(_ovcm_had_build_testing CACHE BUILD_TESTING PROPERTY TYPE SET)
    if(_ovcm_had_build_testing)
        get_property(_ovcm_saved_build_testing CACHE BUILD_TESTING PROPERTY VALUE)
    endif()
    set(BUILD_TESTING OFF)
    set(BUILD_TESTING OFF CACHE BOOL "Disable vendored dependency test targets" FORCE)
    set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
    add_subdirectory("${OVCM_REPAIR_REPO_ROOT}/upstream/libogg"
                     "${CMAKE_CURRENT_BINARY_DIR}/upstream-libogg" EXCLUDE_FROM_ALL)
    add_subdirectory("${OVCM_REPAIR_REPO_ROOT}/upstream/libvorbis"
                     "${CMAKE_CURRENT_BINARY_DIR}/upstream-libvorbis" EXCLUDE_FROM_ALL)
    if(_ovcm_had_build_testing)
        set(BUILD_TESTING "${_ovcm_saved_build_testing}" CACHE BOOL "Restore BUILD_TESTING" FORCE)
        set(BUILD_TESTING "${_ovcm_saved_build_testing}")
    else()
        unset(BUILD_TESTING CACHE)
        unset(BUILD_TESTING)
    endif()

    file(STRINGS "${OVCM_REPAIR_REPO_ROOT}/upstream/libvorbis/configure.ac"
        _OVCM_REPAIR_UPSTREAM_VORBIS_INIT REGEX "^AC_INIT\\(\\[libvorbis\\]")
    string(REGEX MATCH "AC_INIT\\(\\[libvorbis\\],\\[([^]]+)\\]"
        _OVCM_REPAIR_UPSTREAM_VORBIS_MATCH "${_OVCM_REPAIR_UPSTREAM_VORBIS_INIT}")
    set(OVCM_REPAIR_UPSTREAM_VORBIS_VERSION "${CMAKE_MATCH_1}")
    if(NOT OVCM_REPAIR_UPSTREAM_VORBIS_VERSION)
        message(FATAL_ERROR "Could not determine vendored upstream libvorbis version")
    endif()

    set(OVCM_REPAIR_UPSTREAM_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated-upstream-mode3")
    set(OVCM_REPAIR_UPSTREAM_HEADER "${OVCM_REPAIR_UPSTREAM_GENERATED_DIR}/mode3_upstream_headers.generated.h")
    file(MAKE_DIRECTORY "${OVCM_REPAIR_UPSTREAM_GENERATED_DIR}")
    add_executable(ovcm_repair_upstream_mode3_generator
        "${OVCM_REPAIR_REPO_ROOT}/upstream/mf-transform/tools/generate_mode3_upstream_header_table.cpp")
    target_compile_features(ovcm_repair_upstream_mode3_generator PRIVATE cxx_std_17)
    target_compile_definitions(ovcm_repair_upstream_mode3_generator PRIVATE
        OVCM_UPSTREAM_VORBIS_VERSION="${OVCM_REPAIR_UPSTREAM_VORBIS_VERSION}")
    target_include_directories(ovcm_repair_upstream_mode3_generator PRIVATE
        "${OVCM_REPAIR_REPO_ROOT}/upstream/mf-transform/include")
    target_link_libraries(ovcm_repair_upstream_mode3_generator PRIVATE
        Vorbis::vorbisenc Vorbis::vorbis Ogg::ogg)
    add_custom_command(
        OUTPUT "${OVCM_REPAIR_UPSTREAM_HEADER}"
        COMMAND $<TARGET_FILE:ovcm_repair_upstream_mode3_generator>
                "${OVCM_REPAIR_UPSTREAM_HEADER}"
        DEPENDS ovcm_repair_upstream_mode3_generator
        VERBATIM)
    add_custom_target(ovcm_repair_generate_upstream_mode3_table
        DEPENDS "${OVCM_REPAIR_UPSTREAM_HEADER}")
    add_dependencies(ovcm_repair_mode3_profile_catalog
        ovcm_repair_generate_upstream_mode3_table)
    add_dependencies(ovcm_repair_mode3 ovcm_repair_generate_upstream_mode3_table)
    target_sources(ovcm_repair_mode3_profile_catalog PRIVATE
        mode3-repair/mode3_profile_tables_upstream.cpp)
    target_include_directories(ovcm_repair_mode3_profile_catalog PRIVATE
        "${OVCM_REPAIR_UPSTREAM_GENERATED_DIR}")
    target_compile_definitions(ovcm_repair_mode3_profile_catalog PUBLIC
        OVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE=1)
    target_sources(ovcm_repair_mode3 PRIVATE
        mode3-repair/mode3_profile_decode_upstream.cpp
        mode3-repair/mode3_candidate_assessment.cpp)
    target_include_directories(ovcm_repair_mode3 PRIVATE
        "${OVCM_REPAIR_UPSTREAM_GENERATED_DIR}"
        "${OVCM_REPAIR_REPO_ROOT}/upstream/mf-transform/include")
    target_link_libraries(ovcm_repair_mode3 PRIVATE Vorbis::vorbisenc Vorbis::vorbis Ogg::ogg)
endif()

if(MSVC)
    target_compile_options(ovcm_repair_mode3 PRIVATE /W4 /permissive-)
else()
    target_compile_options(ovcm_repair_mode3 PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endif()

add_executable(ovcm-repair cli/main.cpp)
target_link_libraries(ovcm-repair PRIVATE ovcm_repair_common ovcm_repair_mode1 ovcm_repair_mode3)

if(OVCM_REPAIR_BUILD_TESTS)
    enable_testing()
    add_executable(ovcm_repair_format_tests tests/format_tests.cpp)
    target_link_libraries(ovcm_repair_format_tests PRIVATE ovcm_repair_common ovcm_repair_mode1)
    add_test(NAME ovcm_repair_format_tests COMMAND ovcm_repair_format_tests)
    add_executable(ovcm_repair_avi_tests tests/avi_tests.cpp)
    target_compile_definitions(ovcm_repair_avi_tests PRIVATE
        OVCM_REPAIR_REPO_ROOT="${OVCM_REPAIR_REPO_ROOT}")
    target_link_libraries(ovcm_repair_avi_tests PRIVATE ovcm_repair_common ovcm_repair_mode1)
    add_test(NAME ovcm_repair_avi_tests COMMAND ovcm_repair_avi_tests)
    add_executable(ovcm_repair_mode3_catalog_tests tests/mode3_profile_catalog_tests.cpp)
    target_link_libraries(ovcm_repair_mode3_catalog_tests PRIVATE ovcm_repair_common ovcm_repair_mode3)
    add_test(NAME ovcm_repair_mode3_catalog_tests COMMAND ovcm_repair_mode3_catalog_tests)
    add_executable(ovcm_repair_mode3_wave_tests tests/mode3_wave_tests.cpp)
    target_link_libraries(ovcm_repair_mode3_wave_tests PRIVATE ovcm_repair_common ovcm_repair_mode3)
    add_test(NAME ovcm_repair_mode3_wave_tests COMMAND ovcm_repair_mode3_wave_tests)

    if(OVCM_REPAIR_ENABLE_MODE3_RC3_TABLE)
        add_executable(ovcm_repair_mode3_rc3_table_tests tests/mode3_rc3_table_tests.cpp)
        target_link_libraries(ovcm_repair_mode3_rc3_table_tests PRIVATE ovcm_repair_common ovcm_repair_mode3)
        add_test(NAME ovcm_repair_mode3_rc3_table_tests COMMAND ovcm_repair_mode3_rc3_table_tests)
    endif()

    if(OVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE)
        add_executable(ovcm_repair_mode3_upstream_table_tests tests/mode3_upstream_table_tests.cpp)
        target_link_libraries(ovcm_repair_mode3_upstream_table_tests PRIVATE ovcm_repair_common ovcm_repair_mode3)
        add_test(NAME ovcm_repair_mode3_upstream_table_tests COMMAND ovcm_repair_mode3_upstream_table_tests)
    endif()

    if(OVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE)
        add_executable(ovcm_repair_mode3_decode_tests tests/mode3_decode_tests.cpp)
        target_include_directories(ovcm_repair_mode3_decode_tests PRIVATE
            "${OVCM_REPAIR_REPO_ROOT}/upstream/mf-transform/include")
        target_link_libraries(ovcm_repair_mode3_decode_tests PRIVATE
            ovcm_repair_common ovcm_repair_mode3 Vorbis::vorbisenc Vorbis::vorbis Ogg::ogg)
        add_test(NAME ovcm_repair_mode3_decode_tests COMMAND ovcm_repair_mode3_decode_tests)

        add_executable(ovcm_repair_mode1_avi_decode_tests tests/mode1_avi_decode_tests.cpp)
        target_compile_definitions(ovcm_repair_mode1_avi_decode_tests PRIVATE
            OVCM_REPAIR_REPO_ROOT="${OVCM_REPAIR_REPO_ROOT}")
        target_link_libraries(ovcm_repair_mode1_avi_decode_tests PRIVATE
            ovcm_repair_common ovcm_repair_mode1 ovcm_repair_mode3 Vorbis::vorbisenc Vorbis::vorbis Ogg::ogg)
        add_test(NAME ovcm_repair_mode1_avi_decode_tests COMMAND ovcm_repair_mode1_avi_decode_tests)
    endif()

    if(OVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE)
        add_executable(ovcm_repair_mode3_assessment_tests tests/mode3_assessment_tests.cpp)
        target_link_libraries(ovcm_repair_mode3_assessment_tests PRIVATE ovcm_repair_common ovcm_repair_mode3)
        add_test(NAME ovcm_repair_mode3_assessment_tests COMMAND ovcm_repair_mode3_assessment_tests)
    endif()

    if(OVCM_REPAIR_ENABLE_MODE3_RC3_TABLE AND OVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE)
        add_executable(ovcm_repair_mode3_real_fixture_tests tests/mode3_real_fixture_tests.cpp)
        target_compile_definitions(ovcm_repair_mode3_real_fixture_tests PRIVATE
            OVCM_REPAIR_REPO_ROOT="${OVCM_REPAIR_REPO_ROOT}"
            OVCM_REPAIR_CLI_PATH="$<TARGET_FILE:ovcm-repair>")
        target_link_libraries(ovcm_repair_mode3_real_fixture_tests PRIVATE
            ovcm_repair_common ovcm_repair_mode3 Vorbis::vorbisenc Vorbis::vorbis Ogg::ogg)
        add_dependencies(ovcm_repair_mode3_real_fixture_tests ovcm-repair)
        add_test(NAME ovcm_repair_mode3_real_fixture_tests COMMAND ovcm_repair_mode3_real_fixture_tests)
    endif()
endif()

# Mode Converter is a separate product target and has no dependency on either
# Repair command module. Shared profile operations are built with the converter.
if(OVCM_REPAIR_ENABLE_MODE3_RC3_TABLE AND OVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE)
    if(NOT OVCM_REPAIR_ENABLE_MODE3_RC3_TABLE OR
       NOT OVCM_REPAIR_ENABLE_UPSTREAM_MODE3_TABLE)
        message(FATAL_ERROR
            "The Mode Converter requires both ACM/V1 and upstream V2 profile tables.")
    endif()

    add_library(ovcm_common_profile
        common/profile/header_profile_identification.cpp
        common/profile/header_generation.cpp)
    target_compile_features(ovcm_common_profile PUBLIC cxx_std_17)
    target_include_directories(ovcm_common_profile PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/common")
    target_link_libraries(ovcm_common_profile PUBLIC
        ovcm_common_vorbis ovcm_common_ogg)
    if(MSVC)
        target_compile_options(ovcm_common_profile PRIVATE /W4 /permissive-)
    else()
        target_compile_options(ovcm_common_profile PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
    endif()

    add_library(ovcm_mode_converter
        mode-converter/profile_catalog_adapter.cpp
        mode-converter/mode2_profile_adapter.cpp
        mode-converter/mode1_wave_adapter.cpp
        mode-converter/mode3_wave_adapter.cpp
        mode-converter/mode1_input_adapter.cpp
        mode-converter/mode3_input_adapter.cpp)
    target_compile_features(ovcm_mode_converter PUBLIC cxx_std_17)
    target_include_directories(ovcm_mode_converter PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/mode-converter")
    target_link_libraries(ovcm_mode_converter PUBLIC
        ovcm_common_profile ovcm_common_profile_bundle
        ovcm_repair_mode3_profile_catalog ovcm_common_mode2 ovcm_common_mode1
        ovcm_common_mode3)
    if(MSVC)
        target_compile_options(ovcm_mode_converter PRIVATE /W4 /permissive-)
    else()
        target_compile_options(ovcm_mode_converter PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
    endif()

    add_executable(mode-converter
        mode-converter/cli/main.cpp)
    target_compile_features(mode-converter PRIVATE cxx_std_17)
    target_link_libraries(mode-converter PRIVATE ovcm_mode_converter)
    if(MSVC)
        target_compile_options(mode-converter PRIVATE /W4 /permissive-)
    else()
        target_compile_options(mode-converter PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
    endif()

    if(OVCM_REPAIR_BUILD_TESTS)
        add_executable(ovcm_repair_profile_common_tests
            mode-converter/tests/profile_common_tests.cpp)
        target_link_libraries(ovcm_repair_profile_common_tests PRIVATE
            ovcm_common_profile ovcm_common_profile_bundle)
        add_test(NAME ovcm_repair_profile_common_tests
            COMMAND ovcm_repair_profile_common_tests)

        add_executable(ovcm_mode2_profile_adapter_tests
            mode-converter/tests/mode2_profile_adapter_tests.cpp)
        target_compile_definitions(ovcm_mode2_profile_adapter_tests PRIVATE
            OVCM_REPAIR_REPO_ROOT="${OVCM_REPAIR_REPO_ROOT}")
        target_link_libraries(ovcm_mode2_profile_adapter_tests PRIVATE
            ovcm_mode_converter)
        add_test(NAME ovcm_mode2_profile_adapter_tests
            COMMAND ovcm_mode2_profile_adapter_tests)

        add_executable(ovcm_mode1_output_adapter_tests
            mode-converter/tests/mode1_output_adapter_tests.cpp)
        target_link_libraries(ovcm_mode1_output_adapter_tests PRIVATE
            ovcm_mode_converter)
        add_test(NAME ovcm_mode1_output_adapter_tests
            COMMAND ovcm_mode1_output_adapter_tests)

        add_executable(ovcm_mode3_output_adapter_tests
            mode-converter/tests/mode3_output_adapter_tests.cpp)
        target_link_libraries(ovcm_mode3_output_adapter_tests PRIVATE
            ovcm_mode_converter)
        add_test(NAME ovcm_mode3_output_adapter_tests
            COMMAND ovcm_mode3_output_adapter_tests)

        add_executable(ovcm_mode1_input_adapter_tests
            mode-converter/tests/mode1_input_adapter_tests.cpp)
        target_link_libraries(ovcm_mode1_input_adapter_tests PRIVATE
            ovcm_mode_converter)
        add_test(NAME ovcm_mode1_input_adapter_tests
            COMMAND ovcm_mode1_input_adapter_tests)

        add_executable(ovcm_mode3_input_adapter_tests
            mode-converter/tests/mode3_input_adapter_tests.cpp)
        target_link_libraries(ovcm_mode3_input_adapter_tests PRIVATE
            ovcm_mode_converter)
        add_test(NAME ovcm_mode3_input_adapter_tests
            COMMAND ovcm_mode3_input_adapter_tests)

        add_executable(ovcm_mode_converter_decoder_qualification_tests
            mode-converter/tests/decoder_qualification_tests.cpp)
        target_include_directories(ovcm_mode_converter_decoder_qualification_tests PRIVATE
            "${OVCM_REPAIR_REPO_ROOT}/upstream/mf-transform/include")
        target_link_libraries(ovcm_mode_converter_decoder_qualification_tests PRIVATE
            ovcm_mode_converter Vorbis::vorbisenc Vorbis::vorbis Ogg::ogg)
        add_test(NAME ovcm_mode_converter_decoder_qualification
            COMMAND ovcm_mode_converter_decoder_qualification_tests)

        add_test(NAME ovcm_mode_converter_cli_help
            COMMAND mode-converter --help)

        add_executable(ovcm_mode_converter_cli_tests
            mode-converter/tests/cli_integration_tests.cpp)
        target_compile_definitions(ovcm_mode_converter_cli_tests PRIVATE
            OVCM_MODE_CONVERTER_CLI_PATH="$<TARGET_FILE:mode-converter>")
        target_link_libraries(ovcm_mode_converter_cli_tests PRIVATE
            ovcm_mode_converter)
        add_dependencies(ovcm_mode_converter_cli_tests mode-converter)
        add_test(NAME ovcm_mode_converter_cli_integration
            COMMAND ovcm_mode_converter_cli_tests)
    endif()
endif()
