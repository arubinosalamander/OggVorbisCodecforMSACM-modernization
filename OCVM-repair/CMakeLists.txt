cmake_minimum_required(VERSION 3.20)
project(ovcm_repair LANGUAGES CXX)

option(OVCM_REPAIR_BUILD_TESTS "Build Repair core tests" ON)
option(OVCM_REPAIR_BUILD_EXPERIMENTAL_CONVERTER
       "Build the isolated experimental Mode converter" OFF)

add_library(ovcm_repair_common
    common/repair_format.cpp
    common/repair_io.cpp
    common/avi_repair.cpp
    mode3-repair/mode3_profile_catalog.cpp)
target_compile_features(ovcm_repair_common PUBLIC cxx_std_17)
target_include_directories(ovcm_repair_common PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/common"
    "${CMAKE_CURRENT_SOURCE_DIR}/mode3-repair")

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
endif()

# The experimental converter is intentionally not added to the build graph
# until its independent implementation and tests exist. Keeping this option
# OFF by default prevents experimental code from affecting Repair.
if(OVCM_REPAIR_BUILD_EXPERIMENTAL_CONVERTER)
    message(FATAL_ERROR
        "The experimental Mode converter is not implemented yet; disable OVCM_REPAIR_BUILD_EXPERIMENTAL_CONVERTER.")
endif()
