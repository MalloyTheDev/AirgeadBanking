// ============================================================================
// InputParsing.cpp
// Author: Brendan
// Course: CS 210 - Programming Languages
// Description: Parses and validates the text the user types for each prompt.
//              Every function looks at the whole line, so things like "12.5"
//              for years or "12abc" for money get rejected instead of being
//              quietly cut down to 12.
// ============================================================================

#include "InputParsing.h"
#include <cmath>   // for isfinite and signbit
#include <cstdlib> // for strtod
#include <iomanip> // for setprecision
#include <limits>  // for numeric_limits
#include <locale>  // keeps int parsing and output in the classic locale
#include <sstream>
#include <stdexcept>
#include <string>

using namespace std;

namespace {

// true for the same characters isspace treats as whitespace in the C locale
// (compared directly so non-ASCII bytes are never passed to isspace)
bool isWhitespace(char t_character) {
  return t_character == ' ' || t_character == '\t' || t_character == '\n' ||
         t_character == '\v' || t_character == '\f' || t_character == '\r';
}

// only the ASCII digits 0 to 9
bool isDigit(char t_character) {
  return t_character >= '0' && t_character <= '9';
}

// removes whitespace from both ends (also handles a Windows \r at the end)
string trimWhitespace(const string &t_text) {
  string::size_type start = 0;
  while (start < t_text.size() && isWhitespace(t_text[start])) {
    ++start;
  }

  string::size_type end = t_text.size();
  while (end > start && isWhitespace(t_text[end - 1])) {
    --end;
  }

  return t_text.substr(start, end - start);
}

// moves t_position past any digits and returns how many there were
string::size_type skipDigits(const string &t_text,
                             string::size_type &t_position) {
  const string::size_type start = t_position;
  while (t_position < t_text.size() && isDigit(t_text[t_position])) {
    ++t_position;
  }
  return t_position - start;
}

// moves t_position past one + or - if there is one
void skipSign(const string &t_text, string::size_type &t_position) {
  if (t_position < t_text.size() &&
      (t_text[t_position] == '+' || t_text[t_position] == '-')) {
    ++t_position;
  }
}

// checks the text is a plain decimal number like 12, 12.5, .5, 5. or 1e3
// the standard libraries dont agree on things like "inf", "nan" or "0x10",
// so the text is checked here first and the parser only ever sees a number
bool isPlainDecimalNumber(const string &t_text) {
  string::size_type position = 0;
  skipSign(t_text, position);

  const string::size_type wholeDigits = skipDigits(t_text, position);
  string::size_type fractionDigits = 0;
  if (position < t_text.size() && t_text[position] == '.') {
    ++position;
    fractionDigits = skipDigits(t_text, position);
  }
  if (wholeDigits == 0 && fractionDigits == 0) {
    return false; // no digits at all, like "." or "-"
  }

  // optional exponent, it needs at least one digit after the e
  if (position < t_text.size() &&
      (t_text[position] == 'e' || t_text[position] == 'E')) {
    ++position;
    skipSign(t_text, position);
    if (skipDigits(t_text, position) == 0) {
      return false;
    }
  }

  return position == t_text.size();
}

// checks the text is a whole number like 12, +12 or -12
bool isPlainInteger(const string &t_text) {
  string::size_type position = 0;
  skipSign(t_text, position);
  return skipDigits(t_text, position) > 0 && position == t_text.size();
}

// prints a limit without extra zeros, so 100.0 shows up as 100
string formatLimit(double t_value) {
  ostringstream stream;
  stream.imbue(locale::classic());
  stream << setprecision(15) << t_value;
  return stream.str();
}

string formatLimit(int t_value) {
  ostringstream stream;
  stream.imbue(locale::classic());
  stream << t_value;
  return stream.str();
}

} // namespace

// turns the text into a double and makes sure it is in range
double parseNonNegativeDouble(const string &t_text, double t_maxValue) {
  const string trimmed = trimWhitespace(t_text);
  if (!isPlainDecimalNumber(trimmed)) {
    throw runtime_error("Input was not a valid number.");
  }

  // strtod behaves the same on every standard library: a value too small
  // for a double (like 1e-400) becomes 0 and one too big becomes infinity.
  // Stream parsing rejects the tiny case on some platforms but not others.
  // errno is ignored on purpose, the isfinite check below covers overflow.
  // The app never calls setlocale, so strtod uses the "C" locale.
  const char *begin = trimmed.c_str();
  char *end = nullptr;
  double value = strtod(begin, &end);

  // the text is already known to be a number, so this only fails when it
  // is too big for a double at all (like 1e999)
  if (end != begin + trimmed.size() || !isfinite(value)) {
    throw runtime_error("Input was not a valid number.");
  }

  // cant have negative money
  if (value < 0.0) {
    throw runtime_error("Value cannot be negative.");
  }

  if (value > t_maxValue) {
    throw runtime_error("Value cannot be greater than " +
                        formatLimit(t_maxValue) + ".");
  }

  // "-0" passes the checks above (-0.0 is not less than 0.0), so turn it
  // into a plain 0, otherwise it would print as -0.00
  if (signbit(value)) {
    value = 0.0;
  }

  return value;
}

// turns the text into an int and makes sure it is in range
int parsePositiveInt(const string &t_text, int t_maxValue) {
  const string trimmed = trimWhitespace(t_text);
  if (!isPlainInteger(trimmed)) {
    throw runtime_error("Input was not a valid integer.");
  }

  istringstream stream(trimmed);
  stream.imbue(locale::classic());

  // read into a long long first so the int range check below is ours and
  // not whatever the library does on overflow
  long long value = 0;
  stream >> value;

  // only fails here if the number is too big even for a long long
  if (stream.fail()) {
    throw runtime_error("Input was not a valid integer.");
  }

  // too big (or too small) to fit in an int
  if (value < static_cast<long long>(numeric_limits<int>::min()) ||
      value > static_cast<long long>(numeric_limits<int>::max())) {
    throw runtime_error("Input was not a valid integer.");
  }

  // years has to be at least 1
  if (value <= 0) {
    throw runtime_error("Value must be greater than zero.");
  }

  if (value > static_cast<long long>(t_maxValue)) {
    throw runtime_error("Value cannot be greater than " +
                        formatLimit(t_maxValue) + ".");
  }

  return static_cast<int>(value);
}

// same rule the old cin >> char version used: skip whitespace and look at
// the first real character
bool isYesResponse(const string &t_text) {
  for (char character : t_text) {
    if (!isWhitespace(character)) {
      return character == 'y' || character == 'Y';
    }
  }
  return false;
}
