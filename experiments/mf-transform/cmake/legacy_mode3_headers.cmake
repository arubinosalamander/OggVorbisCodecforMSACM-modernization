# Generate the full 88-profile Mode 3 fixed-header tables from the
# preserved RC3 ACM dump. Mode 3 uses the Mode 2 setup pages; Mode 3+ uses
# Mode 2+ pages, matching the original ACM decoder's reconstruction path.
get_filename_component(_OVCM_EXPERIMENT_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(_OVCM_MODE3_DUMP "${_OVCM_EXPERIMENT_ROOT}/src/vorbisacm/dump.inl")
set(_OVCM_MODE3_GENERATOR "${_OVCM_EXPERIMENT_ROOT}/mf-transform/tools/generate_mode3_header_table.py")
set(_OVCM_MODE3_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")

if(NOT EXISTS "${_OVCM_MODE3_DUMP}")
  message(FATAL_ERROR "Missing preserved RC3 header table: ${_OVCM_MODE3_DUMP}")
endif()
find_package(Python3 3.9 COMPONENTS Interpreter REQUIRED)
file(MAKE_DIRECTORY "${_OVCM_MODE3_GENERATED_DIR}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  "${_OVCM_MODE3_DUMP}" "${_OVCM_MODE3_GENERATOR}")
execute_process(
  COMMAND "${Python3_EXECUTABLE}" "${_OVCM_MODE3_GENERATOR}"
          --input "${_OVCM_MODE3_DUMP}"
          --output "${_OVCM_MODE3_GENERATED_DIR}/legacy_mode3_headers_generated.h"
  RESULT_VARIABLE _OVCM_MODE3_GENERATOR_RESULT
  OUTPUT_VARIABLE _OVCM_MODE3_GENERATOR_OUTPUT
  ERROR_VARIABLE _OVCM_MODE3_GENERATOR_ERROR
)
if(NOT _OVCM_MODE3_GENERATOR_RESULT EQUAL 0)
  message(FATAL_ERROR
    "Could not generate Mode 3 fixed-header table:\n"
    "${_OVCM_MODE3_GENERATOR_OUTPUT}\n${_OVCM_MODE3_GENERATOR_ERROR}")
endif()
message(STATUS "${_OVCM_MODE3_GENERATOR_OUTPUT}")
include_directories("${_OVCM_MODE3_GENERATED_DIR}")
