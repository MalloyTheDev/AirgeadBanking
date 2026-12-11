# run_golden.cmake
# Runs the airgead executable with a canned input file on stdin and compares
# what it prints to stdout with an expected output file.
#
# Usage:
#   cmake -DEXECUTABLE=<path to airgead>
#         -DINPUT_FILE=<file piped to stdin>
#         -DEXPECTED_FILE=<expected stdout>
#         [-DEXPECTED_EXIT=0]        exit code the program must return
#         [-DTIMEOUT_SECONDS=10]     a run longer than this counts as a hang
#         [-DALLOW_STDERR=OFF]       by default anything on stderr fails the test
#         [-DACTUAL_OUTPUT_FILE=<path>]  where the program's stdout is saved
#                                        (default: golden_actual.txt in the
#                                        directory cmake is run from)
#         -P run_golden.cmake
#
# The program's output goes straight to files instead of memory, so a
# runaway loop cannot eat RAM while the timeout runs. If stdout ends up far
# bigger than the expected file only about its first 8000 bytes are read
# back and kept. On a mismatch the first 8000 characters of stdout are
# printed, indented so CMake keeps every space exactly as the program
# printed it.
#
# Line endings are normalized to LF on both sides before comparing, so the
# test works the same on Windows (CRLF console output, autocrlf checkouts).

cmake_minimum_required(VERSION 3.16)

foreach(requiredVar EXECUTABLE INPUT_FILE EXPECTED_FILE)
  if(NOT DEFINED ${requiredVar} OR "${${requiredVar}}" STREQUAL "")
    message(FATAL_ERROR "run_golden.cmake: ${requiredVar} was not given.")
  endif()
endforeach()

if(NOT DEFINED EXPECTED_EXIT)
  set(EXPECTED_EXIT 0)
endif()
if(NOT DEFINED TIMEOUT_SECONDS)
  set(TIMEOUT_SECONDS 10)
endif()
if(NOT DEFINED ALLOW_STDERR)
  set(ALLOW_STDERR OFF)
endif()

foreach(neededFile "${EXECUTABLE}" "${INPUT_FILE}" "${EXPECTED_FILE}")
  if(NOT EXISTS "${neededFile}")
    message(FATAL_ERROR "run_golden.cmake: file not found: ${neededFile}")
  endif()
endforeach()

if(NOT DEFINED ACTUAL_OUTPUT_FILE OR ACTUAL_OUTPUT_FILE STREQUAL "")
  set(ACTUAL_OUTPUT_FILE "${CMAKE_CURRENT_BINARY_DIR}/golden_actual.txt")
endif()
set(actualErrorFile "${ACTUAL_OUTPUT_FILE}.stderr")
get_filename_component(actualOutputDir "${ACTUAL_OUTPUT_FILE}" DIRECTORY)
file(MAKE_DIRECTORY "${actualOutputDir}")

execute_process(
  COMMAND "${EXECUTABLE}"
  INPUT_FILE "${INPUT_FILE}"
  OUTPUT_FILE "${ACTUAL_OUTPUT_FILE}"
  ERROR_FILE "${actualErrorFile}"
  RESULT_VARIABLE exitResult
  TIMEOUT ${TIMEOUT_SECONDS})

file(READ "${EXPECTED_FILE}" expectedOutput)
string(REPLACE "\r\n" "\n" expectedOutput "${expectedOutput}")

# A correct run can only be a little bigger than the expected file (CRLF
# line endings on Windows at most double it), so anything far bigger is a
# runaway and is never read into memory in full.
file(SIZE "${EXPECTED_FILE}" expectedSize)
file(SIZE "${ACTUAL_OUTPUT_FILE}" actualSize)
math(EXPR sizeLimit "${expectedSize} * 2 + 65536")
set(outputTooLarge FALSE)
if(actualSize GREATER sizeLimit)
  set(outputTooLarge TRUE)
  file(READ "${ACTUAL_OUTPUT_FILE}" actualOutput LIMIT 8000)
  # keep only the start on disk too, a runaway can write hundreds of MB
  file(WRITE "${ACTUAL_OUTPUT_FILE}" "${actualOutput}")
else()
  file(READ "${ACTUAL_OUTPUT_FILE}" actualOutput)
endif()
string(REPLACE "\r\n" "\n" actualOutput "${actualOutput}")

file(SIZE "${actualErrorFile}" errorSize)
file(READ "${actualErrorFile}" actualError LIMIT 8000)
string(REPLACE "\r\n" "\n" actualError "${actualError}")
file(REMOVE "${actualErrorFile}")

# CMake rewraps unindented lines of a message, which would hide alignment
# problems, so every line of program output is shown with an indent.
function(indent_lines t_text t_outVar)
  string(REGEX REPLACE "\n$" "" indented "${t_text}")
  string(REPLACE "\n" "\n    | " indented "${indented}")
  set(${t_outVar} "    | ${indented}\n" PARENT_SCOPE)
endfunction()

set(failures "")

# A timeout or crash comes back as text instead of a number.
if(NOT exitResult MATCHES "^-?[0-9]+$")
  string(APPEND failures
    "  Program did not exit normally: ${exitResult}"
    " (timeout is ${TIMEOUT_SECONDS} s)\n")
elseif(NOT exitResult EQUAL EXPECTED_EXIT)
  string(APPEND failures
    "  Exit code was ${exitResult}, expected ${EXPECTED_EXIT}\n")
endif()

if(NOT ALLOW_STDERR AND errorSize GREATER 0)
  indent_lines("${actualError}" shownError)
  string(APPEND failures
    "  Program wrote ${errorSize} bytes to stderr (first 8000 shown):\n"
    "${shownError}")
endif()

if(outputTooLarge)
  string(APPEND failures
    "  stdout was ${actualSize} bytes, far more than the ${expectedSize} byte"
    " expected file, so it was not compared line by line\n")
elseif(NOT actualOutput STREQUAL expectedOutput)
  # Walk both outputs line by line to report the first line that differs.
  set(lineNumber 1)
  set(restActual "${actualOutput}")
  set(restExpected "${expectedOutput}")
  while(TRUE)
    string(FIND "${restActual}" "\n" actualBreak)
    string(FIND "${restExpected}" "\n" expectedBreak)
    if(actualBreak EQUAL -1)
      set(actualLine "${restActual}")
    else()
      string(SUBSTRING "${restActual}" 0 ${actualBreak} actualLine)
    endif()
    if(expectedBreak EQUAL -1)
      set(expectedLine "${restExpected}")
    else()
      string(SUBSTRING "${restExpected}" 0 ${expectedBreak} expectedLine)
    endif()

    if(NOT actualLine STREQUAL expectedLine OR actualBreak EQUAL -1
       OR expectedBreak EQUAL -1)
      break()
    endif()

    math(EXPR actualBreak "${actualBreak} + 1")
    math(EXPR expectedBreak "${expectedBreak} + 1")
    string(SUBSTRING "${restActual}" ${actualBreak} -1 restActual)
    string(SUBSTRING "${restExpected}" ${expectedBreak} -1 restExpected)
    math(EXPR lineNumber "${lineNumber} + 1")
  endwhile()

  string(APPEND failures
    "  stdout does not match ${EXPECTED_FILE}\n"
    "  First difference at line ${lineNumber}:\n"
    "    expected: [${expectedLine}]\n"
    "    actual:   [${actualLine}]\n")
endif()

if(NOT failures STREQUAL "")
  # show the start of stdout so the problem is visible right in the log
  string(LENGTH "${actualOutput}" shownLength)
  if(shownLength GREATER 8000)
    string(SUBSTRING "${actualOutput}" 0 8000 actualOutput)
  endif()
  indent_lines("${actualOutput}" shownOutput)
  if(outputTooLarge)
    set(savedNote "About the first 8000 bytes of stdout saved to")
  else()
    set(savedNote "Full stdout saved to")
  endif()
  string(APPEND failures
    "  ${savedNote} ${ACTUAL_OUTPUT_FILE}\n"
    "  First part of stdout:\n"
    "${shownOutput}")
endif()

if(NOT failures STREQUAL "")
  message(FATAL_ERROR "Golden test failed for ${INPUT_FILE}\n${failures}")
endif()

message(STATUS "Golden test passed: ${INPUT_FILE}")
