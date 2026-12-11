cmake_minimum_required(VERSION 3.16)

project(AirgeadBanking
  VERSION 1.1.0
  DESCRIPTION "Airgead Banking investment calculator"
  LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Default to a Release build for single-config generators when nothing is set.
get_property(AIRGEAD_IS_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT AIRGEAD_IS_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
  set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS
    Debug Release RelWithDebInfo MinSizeRel)
endif()

option(AIRGEAD_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(AIRGEAD_ENABLE_SANITIZERS
  "Build with AddressSanitizer and UndefinedBehaviorSanitizer (GCC/Clang only)" OFF)

set(AIRGEAD_GCC_LIKE "$<CXX_COMPILER_ID:GNU,Clang,AppleClang>")
set(AIRGEAD_MSVC "$<CXX_COMPILER_ID:MSVC>")

# Shared compile settings. Every target links this so the flags stay in one
# place.
add_library(airgead_options INTERFACE)

set(AIRGEAD_GCC_WARNINGS
  -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
  -Wnull-dereference -Wformat=2 -Wcast-align)
set(AIRGEAD_MSVC_WARNINGS /W4 /permissive-)

target_compile_options(airgead_options INTERFACE
  "$<${AIRGEAD_GCC_LIKE}:${AIRGEAD_GCC_WARNINGS}>"
  "$<${AIRGEAD_MSVC}:${AIRGEAD_MSVC_WARNINGS}>")

if(AIRGEAD_WARNINGS_AS_ERRORS)
  target_compile_options(airgead_options INTERFACE
    $<${AIRGEAD_GCC_LIKE}:-Werror>
    $<${AIRGEAD_MSVC}:/WX>)
endif()

if(AIRGEAD_ENABLE_SANITIZERS)
  if(NOT CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
    message(FATAL_ERROR
      "AIRGEAD_ENABLE_SANITIZERS is only supported with GCC or Clang "
      "(compiler is ${CMAKE_CXX_COMPILER_ID}).")
  endif()
  set(AIRGEAD_SANITIZER_FLAGS
    -fsanitize=address,undefined
    -fno-sanitize-recover=undefined
    -fno-omit-frame-pointer)
  target_compile_options(airgead_options INTERFACE ${AIRGEAD_SANITIZER_FLAGS})
  target_link_options(airgead_options INTERFACE ${AIRGEAD_SANITIZER_FLAGS})
endif()

# Core logic, shared by the app and the unit tests.
add_library(airgead_core STATIC
  Investment.cpp
  Investment.h
  InputParsing.cpp
  InputParsing.h)
target_include_directories(airgead_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(airgead_core PUBLIC airgead_options)

# The console app.
add_executable(airgead main.cpp)
target_link_libraries(airgead PRIVATE airgead_core)

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
enable_testing()

add_executable(airgead_unit_tests
  tests/unit_tests.cpp
  tests/test_framework.h)
target_include_directories(airgead_unit_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/tests)
target_link_libraries(airgead_unit_tests PRIVATE airgead_core)

add_test(NAME airgead_unit_tests COMMAND airgead_unit_tests)
set_tests_properties(airgead_unit_tests PROPERTIES TIMEOUT 60)

# Golden tests pipe tests/golden/<name>.in into the app and compare stdout
# with tests/golden/<name>.expected. The script also checks the exit code and
# has its own timeout so a program that hangs on input fails instead of
# blocking the run.
set(AIRGEAD_GOLDEN_DIR ${CMAKE_CURRENT_SOURCE_DIR}/tests/golden)

function(airgead_add_golden_test t_name t_expectedExit)
  add_test(NAME golden_${t_name}
    COMMAND ${CMAKE_COMMAND}
      -DEXECUTABLE=$<TARGET_FILE:airgead>
      -DINPUT_FILE=${AIRGEAD_GOLDEN_DIR}/${t_name}.in
      -DEXPECTED_FILE=${AIRGEAD_GOLDEN_DIR}/${t_name}.expected
      -DEXPECTED_EXIT=${t_expectedExit}
      -DTIMEOUT_SECONDS=10
      -DACTUAL_OUTPUT_FILE=${CMAKE_CURRENT_BINARY_DIR}/golden_${t_name}.actual
      -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_golden.cmake)
  set_tests_properties(golden_${t_name} PROPERTIES TIMEOUT 30)
endfunction()

airgead_add_golden_test(valid_run 0)
airgead_add_golden_test(end_of_input 0)
airgead_add_golden_test(input_errors_and_rerun 0)
airgead_add_golden_test(rejects_bad_input 0)
