// ============================================================================
// test_framework.h
// Author: Brendan
// Course: CS 210 - Programming Languages
// Description: A very small unit test harness so the tests dont need any
//              outside library. TEST registers a test, the CHECK macros
//              record failures without stopping the test, and runAllTests
//              runs everything and prints a pass/fail summary.
// ============================================================================

#ifndef AIRGEAD_BANKING_TEST_FRAMEWORK_H_
#define AIRGEAD_BANKING_TEST_FRAMEWORK_H_

#include <cmath>
#include <cstddef>
#include <exception>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

namespace airgead_test {

using TestFunction = void (*)();

// one registered test
struct TestCase {
  std::string name;
  TestFunction function;
};

// every test that TEST has registered, in the order they appear
inline std::vector<TestCase> &testRegistry() {
  static std::vector<TestCase> s_tests;
  return s_tests;
}

// failed checks in the test that is running right now
inline int &currentFailureCount() {
  static int s_failures = 0;
  return s_failures;
}

// every check that ran, passed or not
inline long &totalCheckCount() {
  static long s_checks = 0;
  return s_checks;
}

// used by TEST to add a test to the registry before main runs
class TestRegistrar {
public:
  TestRegistrar(const char *t_name, TestFunction t_function) {
    testRegistry().push_back(TestCase{t_name, t_function});
  }
};

// turns a value into text for failure messages
// strings get quotes and escapes so whitespace problems are easy to see
inline std::string describe(const std::string &t_value) {
  std::string text = "\"";
  for (char character : t_value) {
    switch (character) {
    case '\n':
      text += "\\n";
      break;
    case '\t':
      text += "\\t";
      break;
    case '\r':
      text += "\\r";
      break;
    case '"':
      text += "\\\"";
      break;
    case '\\':
      text += "\\\\";
      break;
    default:
      text += character;
      break;
    }
  }
  text += "\"";
  return text;
}

inline std::string describe(const char *t_value) {
  return t_value == nullptr ? std::string("(null)")
                            : describe(std::string(t_value));
}

inline std::string describe(bool t_value) { return t_value ? "true" : "false"; }

template <typename T> std::string describe(const T &t_value) {
  std::ostringstream stream;
  stream << std::setprecision(std::numeric_limits<double>::max_digits10)
         << t_value;
  return stream.str();
}

// records one failed check and prints where it happened
inline void reportFailure(const char *t_file, int t_line,
                          const std::string &t_message) {
  ++currentFailureCount();
  std::cout << "    FAILED " << t_file << ":" << t_line << ": " << t_message
            << std::endl;
}

inline void checkTrue(bool t_condition, const char *t_expressionText,
                      const char *t_file, int t_line) {
  ++totalCheckCount();
  if (!t_condition) {
    reportFailure(t_file, t_line,
                  std::string("CHECK(") + t_expressionText + ")");
  }
}

template <typename A, typename B>
void checkEqual(const A &t_actual, const B &t_expected,
                const char *t_actualText, const char *t_expectedText,
                const char *t_file, int t_line) {
  ++totalCheckCount();
  if (!(t_actual == t_expected)) {
    reportFailure(t_file, t_line,
                  std::string("CHECK_EQ(") + t_actualText + ", " +
                      t_expectedText +
                      ")\n      actual:   " + describe(t_actual) +
                      "\n      expected: " + describe(t_expected));
  }
}

inline void checkNear(double t_actual, double t_expected, double t_tolerance,
                      const char *t_actualText, const char *t_expectedText,
                      const char *t_file, int t_line) {
  ++totalCheckCount();
  // written this way so a NaN on either side always fails
  if (!(std::fabs(t_actual - t_expected) <= t_tolerance)) {
    reportFailure(t_file, t_line,
                  std::string("CHECK_NEAR(") + t_actualText + ", " +
                      t_expectedText +
                      ")\n      actual:    " + describe(t_actual) +
                      "\n      expected:  " + describe(t_expected) +
                      "\n      tolerance: " + describe(t_tolerance));
  }
}

// used by CHECK_THROWS_WITH once the right exception type was caught
inline void checkExceptionMessage(const char *t_actualMessage,
                                  const std::string &t_expectedMessage,
                                  const char *t_statementText,
                                  const char *t_file, int t_line) {
  const std::string actualMessage =
      t_actualMessage == nullptr ? std::string() : std::string(t_actualMessage);
  if (actualMessage != t_expectedMessage) {
    reportFailure(
        t_file, t_line,
        std::string("CHECK_THROWS_WITH(") + t_statementText +
            ") wrong message\n      actual:   " + describe(actualMessage) +
            "\n      expected: " + describe(t_expectedMessage));
  }
}

// used by CHECK_THROWS_WITH when nothing (or the wrong thing) was thrown
inline void reportThrowProblem(const char *t_statementText,
                               const char *t_problem, const char *t_file,
                               int t_line) {
  reportFailure(t_file, t_line,
                std::string("CHECK_THROWS_WITH(") + t_statementText + ") " +
                    t_problem);
}

// runs every registered test, prints a summary and returns the exit code
// (0 only if at least one test ran and none of them failed)
inline int runAllTests() {
  int passedTests = 0;
  int failedTests = 0;
  std::vector<std::string> failedNames;

  for (const TestCase &test : testRegistry()) {
    currentFailureCount() = 0;
    std::cout << "[ RUN    ] " << test.name << std::endl;

    try {
      test.function();
    } catch (const std::exception &t_error) {
      reportFailure(__FILE__, __LINE__,
                    std::string("unexpected exception: ") + t_error.what());
    } catch (...) {
      reportFailure(__FILE__, __LINE__, "unexpected non-standard exception");
    }

    if (currentFailureCount() == 0) {
      ++passedTests;
      std::cout << "[     OK ] " << test.name << std::endl;
    } else {
      ++failedTests;
      failedNames.push_back(test.name);
      std::cout << "[ FAILED ] " << test.name << std::endl;
    }
  }

  std::cout << std::endl;
  std::cout << "Tests run: " << (passedTests + failedTests)
            << ", passed: " << passedTests << ", failed: " << failedTests
            << " (" << totalCheckCount() << " checks)" << std::endl;

  for (const std::string &name : failedNames) {
    std::cout << "  failed: " << name << std::endl;
  }

  if (testRegistry().empty()) {
    std::cout << "No tests were registered." << std::endl;
    return 1;
  }

  return failedTests == 0 ? 0 : 1;
}

} // namespace airgead_test

// registers a test function with the given name
#define TEST(name)                                                             \
  static void airgeadTest_##name();                                            \
  static const ::airgead_test::TestRegistrar airgeadRegistrar_##name(          \
      #name, &airgeadTest_##name);                                             \
  static void airgeadTest_##name()

// passes if the condition is true
#define CHECK(condition)                                                       \
  ::airgead_test::checkTrue(static_cast<bool>(condition), #condition,          \
                            __FILE__, __LINE__)

// passes if actual == expected (types should match to avoid warnings)
#define CHECK_EQ(actual, expected)                                             \
  ::airgead_test::checkEqual((actual), (expected), #actual, #expected,         \
                             __FILE__, __LINE__)

// passes if the two doubles are within tolerance of each other
#define CHECK_NEAR(actual, expected, tolerance)                                \
  ::airgead_test::checkNear((actual), (expected), (tolerance), #actual,        \
                            #expected, __FILE__, __LINE__)

// passes if the statement throws exceptionType with exactly this what() text
#define CHECK_THROWS_WITH(statement, exceptionType, expectedMessage)           \
  do {                                                                         \
    ++::airgead_test::totalCheckCount();                                       \
    bool airgeadThrew = false;                                                 \
    try {                                                                      \
      statement;                                                               \
    } catch (const exceptionType &airgeadError) {                              \
      airgeadThrew = true;                                                     \
      ::airgead_test::checkExceptionMessage(airgeadError.what(),               \
                                            (expectedMessage), #statement,     \
                                            __FILE__, __LINE__);               \
    } catch (...) {                                                            \
      airgeadThrew = true;                                                     \
      ::airgead_test::reportThrowProblem(                                      \
          #statement, "threw the wrong exception type", __FILE__, __LINE__);   \
    }                                                                          \
    if (!airgeadThrew) {                                                       \
      ::airgead_test::reportThrowProblem(#statement, "did not throw",          \
                                         __FILE__, __LINE__);                  \
    }                                                                          \
  } while (false)

#endif // AIRGEAD_BANKING_TEST_FRAMEWORK_H_
