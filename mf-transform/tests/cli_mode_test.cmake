if(NOT DEFINED CLI OR NOT DEFINED INPUT OR NOT DEFINED OUTPUT OR NOT DEFINED EXPECTED_TAG)
  message(FATAL_ERROR "CLI, INPUT, OUTPUT and EXPECTED_TAG are required")
endif()

file(REMOVE "${OUTPUT}")
if(DEFINED MODE AND NOT MODE STREQUAL "")
  execute_process(
    COMMAND "${CLI}" -e -i "${INPUT}" -o "${OUTPUT}" -m "${MODE}" -q 5
    RESULT_VARIABLE result
    OUTPUT_VARIABLE stdout
    ERROR_VARIABLE stderr)
else()
  execute_process(
    COMMAND "${CLI}" -e -i "${INPUT}" -o "${OUTPUT}" -q 5
    RESULT_VARIABLE result
    OUTPUT_VARIABLE stdout
    ERROR_VARIABLE stderr)
endif()

if(NOT result EQUAL 0)
  message(FATAL_ERROR "CLI encode failed (${result}): ${stderr}")
endif()
if(NOT EXISTS "${OUTPUT}")
  message(FATAL_ERROR "CLI did not create output WAVE")
endif()

file(READ "${OUTPUT}" actual_tag OFFSET 20 LIMIT 2 HEX)
string(TOLOWER "${actual_tag}" actual_tag)
if(NOT actual_tag STREQUAL EXPECTED_TAG)
  message(FATAL_ERROR "Expected WAVE tag ${EXPECTED_TAG}, got ${actual_tag}")
endif()
