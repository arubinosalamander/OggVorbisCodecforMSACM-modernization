cmake_minimum_required(VERSION 3.20)
project(ovcm_repair LANGUAGES CXX)

option(OVCM_REPAIR_BUILD_TESTS "Build Repair core tests" ON)
option(OVCM_REPAIR_BUILD_EXPERIMENTAL_CONVERTER
       "Build the isolated experimental Mode converter" OFF)
option(OVCM_REPAIR_ENABLE_MODE3_RC3_TABLE
       "Generate and load the preserved product RC3 Mode 3 profile table" OFF)

add_library(ovcm_repair_common
    common/repair_format.cpp
    common/repair_io.cpp
    common/avi_repair.cpp
    mode3-repair/mode3_profile_catalog.cpp)
target_compile_features(ovcm_repair_common PUBLIC cxx_std_17)
target_include_directories(ovcm_repair_common PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/common"
    "${CMAKE_CURRENT_SOURCE_DIR}/mode3-repair")

if(OVCM_REPAIR_ENABLE_MODE3_RC3_TABLE)
    find_package(Python3 3.9 COMPONENTS Interpreter REQUIRED)
    get_filename_component(OVCM_REPAIR_REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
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
            "Could not generate the preserved RC3 Mode 3 table:\n"
            "${OVCM_REPAIR_MODE3_GENERATOR_OUTPUT}\n${OVCM_REPAIR_MODE3_GENERATOR_ERROR}")
    endif()
    target_sources(ovcm_repair_common PRIVATE mode3-repair/mode3_profile_tables_rc3.cpp)
    target_include_directories(ovcm_repair_common PRIVATE "${OVCM_REPAIR_MODE3_GENERATED_DIR}")
    target_compile_definitions(ovcm_repair_common PUBLIC OVCM_REPAIR_ENABLE_MODE3_RC3_TABLE=1)
endif()

if(MSVC)
    target_compile_options(ovcm_repair_common PRIVATE /W4 /permissive-)
else()
    target_compile_options(ovcm_repair_common PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endif()

add_executable(ovcm-repair cli/main.cpp)
target_link_libraries(ovcm-repair PRIVATE ovcm_repair_common)

if(OVCM_REPAIR_BUILD_TESTS)
    enable_testing()
    add_executable(ovcm_repair_format_tests tests/format_tests.cpp)
    target_link_libraries(ovcm_repair_format_tests PRIVATE ovcm_repair_common)
    add_test(NAME ovcm_repair_format_tests COMMAND ovcm_repair_format_tests)
    add_executable(ovcm_repair_avi_tests tests/avi_tests.cpp)
    target_link_libraries(ovcm_repair_avi_tests PRIVATE ovcm_repair_common)
    add_test(NAME ovcm_repair_avi_tests COMMAND ovcm_repair_avi_tests)
    add_executable(ovcm_repair_mode3_catalog_tests tests/mode3_profile_catalog_tests.cpp)
    target_link_libraries(ovcm_repair_mode3_catalog_tests PRIVATE ovcm_repair_common)
    add_test(NAME ovcm_repair_mode3_catalog_tests COMMAND ovcm_repair_mode3_catalog_tests)

    if(OVCM_REPAIR_ENABLE_MODE3_RC3_TABLE)
        add_executable(ovcm_repair_mode3_rc3_table_tests tests/mode3_rc3_table_tests.cpp)
        target_link_libraries(ovcm_repair_mode3_rc3_table_tests PRIVATE ovcm_repair_common)
        add_test(NAME ovcm_repair_mode3_rc3_table_tests COMMAND ovcm_repair_mode3_rc3_table_tests)
    endif()
endif()

# The experimental converter is intentionally not added to the build graph
# until its independent implementation and tests exist. Keeping this option
# OFF by default prevents experimental code from affecting Repair.
if(OVCM_REPAIR_BUILD_EXPERIMENTAL_CONVERTER)
    message(FATAL_ERROR
        "The experimental Mode converter is not implemented yet; disable OVCM_REPAIR_BUILD_EXPERIMENTAL_CONVERTER.")
endif()
