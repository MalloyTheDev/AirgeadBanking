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
#         [-DACTUAL_OUTPUT_FILE=<path>]  where to save stdout on a mismatch
#                                        (otherwise it is printed, cut at
#                                        8000 characters)
#         -P run_golden.cmake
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

execute_process(
  COMMAND "${EXECUTABLE}"
  INPUT_FILE "${INPUT_FILE}"
  OUTPUT_VARIABLE actualOutput
  ERROR_VARIABLE actualError
  RESULT_VARIABLE exitResult
  TIMEOUT ${TIMEOUT_SECONDS})

file(READ "${EXPECTED_FILE}" expectedOutput)

string(REPLACE "\r\n" "\n" actualOutput "${actualOutput}")
string(REPLACE "\r\n" "\n" expectedOutput "${expectedOutput}")
string(REPLACE "\r\n" "\n" actualError "${actualError}")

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

if(NOT ALLOW_STDERR AND NOT actualError STREQUAL "")
  string(APPEND failures "  Program wrote to stderr:\n${actualError}\n")
endif()

if(NOT actualOutput STREQUAL expectedOutput)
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

  if(DEFINED ACTUAL_OUTPUT_FILE AND NOT ACTUAL_OUTPUT_FILE STREQUAL "")
    file(WRITE "${ACTUAL_OUTPUT_FILE}" "${actualOutput}")
    string(APPEND failures "  Full stdout saved to ${ACTUAL_OUTPUT_FILE}\n")
  else()
    # Keep the log readable if a runaway loop printed a huge amount.
    string(LENGTH "${actualOutput}" actualLength)
    if(actualLength GREATER 8000)
      string(SUBSTRING "${actualOutput}" 0 8000 shownOutput)
      set(shownNote "(first 8000 of ${actualLength} characters)")
    else()
      set(shownOutput "${actualOutput}")
      set(shownNote "")
    endif()
    string(APPEND failures
      "  stdout ${shownNote}:\n"
      "----- begin actual -----\n${shownOutput}\n"
      "----- end actual -----\n")
  endif()
endif()

if(NOT failures STREQUAL "")
  message(FATAL_ERROR "Golden test failed for ${INPUT_FILE}\n${failures}")
endif()

message(STATUS "Golden test passed: ${INPUT_FILE}")
