// ============================================================================
// InputParsing.h
// Author: Brendan
// Course: CS 210 - Programming Languages
// Description: Helpers that turn one line of user input into a checked
//              number (or a yes/no answer) for the Airgead Banking app.
//              They throw runtime_error with a message the user can read.
// ============================================================================

#ifndef AIRGEAD_BANKING_INPUT_PARSING_H_
#define AIRGEAD_BANKING_INPUT_PARSING_H_

#include <string>

// upper limits so huge values cant overflow or print forever
constexpr double kMaxCurrencyAmount = 1000000000.0; // one billion dollars
constexpr double kMaxAnnualInterestPercent = 100.0;
constexpr int kMaxYears = 100;

// reads a number that is zero or more and no bigger than t_maxValue
// leading and trailing whitespace is fine, anything else extra is not
double parseNonNegativeDouble(const std::string &t_text, double t_maxValue);

// reads a whole number that is at least 1 and no bigger than t_maxValue
int parsePositiveInt(const std::string &t_text, int t_maxValue);

// true if the first non-whitespace character is a y or Y
bool isYesResponse(const std::string &t_text);

#endif // AIRGEAD_BANKING_INPUT_PARSING_H_
