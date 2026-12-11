// ============================================================================
// unit_tests.cpp
// Author: Brendan
// Course: CS 210 - Programming Languages
// Description: Unit tests for the Investment class and the input parsing
//              helpers. Run the built executable and it prints a summary and
//              returns nonzero if anything failed.
// ============================================================================

#include "InputParsing.h"
#include "Investment.h"
#include "test_framework.h"

#include <cmath>
#include <cstddef>
#include <iomanip>
#include <ios>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <streambuf>
#include <string>
#include <vector>

namespace {

// reference values for the report math
// these were worked out with exact fractions in Python (no rounding at all)
// using the same month by month formula, then rounded to 12 decimal places
struct ExpectedRow {
  double balance;
  double interest;
};

// tolerance for comparing against the exact values above
// the doubles only differ from exact math by tiny rounding errors
constexpr double kTolerance = 1e-8;

// the report part of the app's output for the sample run with the inputs
// 1, 50, 5, 5 (the trailing spaces in the rows are part of the format)
const std::string kExpectedReportWithout =
    "\n"
    "==================================================================\n"
    "     Balance and Interest Without Additional Monthly Deposits\n"
    "==================================================================\n"
    "    Year        Year End Balance      Year End Earned Interest\n"
    "------------------------------------------------------------------\n"
    "       1             $ 1.05                   $ 0.05        \n"
    "       2             $ 1.10                   $ 0.05        \n"
    "       3             $ 1.16                   $ 0.06        \n"
    "       4             $ 1.22                   $ 0.06        \n"
    "       5             $ 1.28                   $ 0.06        \n";

const std::string kExpectedReportWith =
    "\n"
    "==================================================================\n"
    "      Balance and Interest With Additional Monthly Deposits\n"
    "==================================================================\n"
    "    Year        Year End Balance      Year End Earned Interest\n"
    "------------------------------------------------------------------\n"
    "       1             $ 617.55                 $ 16.55       \n"
    "       2             $ 1265.65                $ 48.10       \n"
    "       3             $ 1946.90                $ 81.25       \n"
    "       4             $ 2663.01                $ 116.11      \n"
    "       5             $ 3415.76                $ 152.75      \n";

// header only, what a report looks like when there are no years to show
const std::string kExpectedEmptyReportWith =
    "\n"
    "==================================================================\n"
    "      Balance and Interest With Additional Monthly Deposits\n"
    "==================================================================\n"
    "    Year        Year End Balance      Year End Earned Interest\n"
    "------------------------------------------------------------------\n";

// compares a list of results against the expected rows
void checkResults(const std::vector<YearlyResult> &t_actual,
                  const std::vector<ExpectedRow> &t_expected) {
  CHECK_EQ(t_actual.size(), t_expected.size());
  if (t_actual.size() != t_expected.size()) {
    return;
  }
  for (std::size_t index = 0; index < t_actual.size(); ++index) {
    CHECK_EQ(t_actual[index].year, static_cast<int>(index) + 1);
    CHECK_NEAR(t_actual[index].yearEndBalance, t_expected[index].balance,
               kTolerance);
    CHECK_NEAR(t_actual[index].yearEndInterest, t_expected[index].interest,
               kTolerance);
  }
}

// the original (pre-refactor) loop, copied operation for operation
// the new code has to match it bit for bit so printed output never changes
std::vector<YearlyResult> originalAlgorithm(double t_initialAmount,
                                            double t_deposit,
                                            double t_annualInterest,
                                            int t_numberOfYears) {
  std::vector<YearlyResult> results;
  double balance = t_initialAmount;
  for (int year = 1; year <= t_numberOfYears; ++year) {
    double yearInterest = 0.0;
    for (int month = 1; month <= 12; ++month) {
      double monthlyInterest =
          (balance + t_deposit) * ((t_annualInterest / 100.0) / 12.0);
      yearInterest += monthlyInterest;
      balance += t_deposit + monthlyInterest;
    }
    results.push_back(YearlyResult{year, balance, yearInterest});
  }
  return results;
}

// the without-deposit loop exactly as the original code had it
std::vector<YearlyResult> originalAlgorithmNoDeposit(double t_initialAmount,
                                                     double t_annualInterest,
                                                     int t_numberOfYears) {
  std::vector<YearlyResult> results;
  double balance = t_initialAmount;
  for (int year = 1; year <= t_numberOfYears; ++year) {
    double yearInterest = 0.0;
    for (int month = 1; month <= 12; ++month) {
      double monthlyInterest =
          (balance + 0.0) * ((t_annualInterest / 100.0) / 12.0);
      yearInterest += monthlyInterest;
      balance += monthlyInterest;
    }
    results.push_back(YearlyResult{year, balance, yearInterest});
  }
  return results;
}

// checks two result lists are exactly equal, not just close
void checkIdentical(const std::vector<YearlyResult> &t_actual,
                    const std::vector<YearlyResult> &t_expected) {
  CHECK_EQ(t_actual.size(), t_expected.size());
  if (t_actual.size() != t_expected.size()) {
    return;
  }
  for (std::size_t index = 0; index < t_actual.size(); ++index) {
    CHECK_EQ(t_actual[index].year, t_expected[index].year);
    CHECK_EQ(t_actual[index].yearEndBalance, t_expected[index].yearEndBalance);
    CHECK_EQ(t_actual[index].yearEndInterest,
             t_expected[index].yearEndInterest);
  }
}

// checks balance_n = balance_(n-1) + 12 * deposit + interest_n for every year
void checkYearInvariant(const std::vector<YearlyResult> &t_results,
                        double t_initialAmount, double t_deposit) {
  double previousBalance = t_initialAmount;
  for (const YearlyResult &result : t_results) {
    double expected =
        previousBalance + 12.0 * t_deposit + result.yearEndInterest;
    // relative tolerance so this works for large balances too
    double tolerance = 1e-9 * std::fmax(1.0, std::fabs(expected));
    CHECK_NEAR(result.yearEndBalance, expected, tolerance);
    previousBalance = result.yearEndBalance;
  }
}

// points std::cout at a string buffer for as long as it exists
class CoutCapture {
public:
  CoutCapture() : m_oldBuffer(std::cout.rdbuf(m_buffer.rdbuf())) {}
  ~CoutCapture() { std::cout.rdbuf(m_oldBuffer); }
  CoutCapture(const CoutCapture &) = delete;
  CoutCapture &operator=(const CoutCapture &) = delete;

  std::string text() const { return m_buffer.str(); }

private:
  std::ostringstream m_buffer;
  std::streambuf *m_oldBuffer;
};

} // namespace

// ---------------------------------------------------------------------------
// constructors, getters and setters
// ---------------------------------------------------------------------------

TEST(DefaultConstructorZerosEverything) {
  const Investment investment;
  CHECK_EQ(investment.getInitialAmount(), 0.0);
  CHECK_EQ(investment.getMonthlyDeposit(), 0.0);
  CHECK_EQ(investment.getAnnualInterest(), 0.0);
  CHECK_EQ(investment.getNumberOfYears(), 0);
}

TEST(ValueConstructorStoresEveryField) {
  const Investment investment(1.0, 50.0, 5.0, 5);
  CHECK_EQ(investment.getInitialAmount(), 1.0);
  CHECK_EQ(investment.getMonthlyDeposit(), 50.0);
  CHECK_EQ(investment.getAnnualInterest(), 5.0);
  CHECK_EQ(investment.getNumberOfYears(), 5);
}

TEST(SettersUpdateEachFieldOnTheirOwn) {
  Investment investment(1.0, 2.0, 3.0, 4);

  investment.setInitialAmount(1000.5);
  CHECK_EQ(investment.getInitialAmount(), 1000.5);
  CHECK_EQ(investment.getMonthlyDeposit(), 2.0);

  investment.setMonthlyDeposit(250.25);
  CHECK_EQ(investment.getMonthlyDeposit(), 250.25);
  CHECK_EQ(investment.getAnnualInterest(), 3.0);

  investment.setAnnualInterest(7.5);
  CHECK_EQ(investment.getAnnualInterest(), 7.5);
  CHECK_EQ(investment.getNumberOfYears(), 4);

  investment.setNumberOfYears(30);
  CHECK_EQ(investment.getNumberOfYears(), 30);
  CHECK_EQ(investment.getInitialAmount(), 1000.5);
}

TEST(SettersChangeTheCalculation) {
  Investment investment;
  investment.setInitialAmount(1.0);
  investment.setMonthlyDeposit(50.0);
  investment.setAnnualInterest(5.0);
  investment.setNumberOfYears(5);
  checkIdentical(investment.calculateWithMonthlyDeposits(),
                 Investment(1.0, 50.0, 5.0, 5).calculateWithMonthlyDeposits());
}

// ---------------------------------------------------------------------------
// calculation results against exact reference values
// ---------------------------------------------------------------------------

TEST(SampleRunWithoutDeposits) {
  const Investment investment(1.0, 50.0, 5.0, 5);
  checkResults(investment.calculateWithoutMonthlyDeposits(),
               {{1.051161897882, 0.051161897882},
                {1.104941335558, 0.053779437677},
                {1.161472231333, 0.056530895775},
                {1.220895355025, 0.059423123692},
                {1.283358678504, 0.062463323478}});
}

TEST(SampleRunWithDeposits) {
  const Investment investment(1.0, 50.0, 5.0, 5);
  checkResults(investment.calculateWithMonthlyDeposits(),
               {{617.552031372767, 16.552031372767},
                {1265.648034813402, 48.096003440635},
                {1946.901859799626, 81.253824986225},
                {2663.009923411336, 116.108063611710},
                {3415.755434645834, 152.745511234498}});
}

TEST(TenYearsAtSevenAndAHalfPercent) {
  const Investment investment(10000.0, 250.0, 7.5, 10);
  checkResults(investment.calculateWithoutMonthlyDeposits(),
               {{10776.325988560301, 776.325988560301},
                {11612.920181172014, 836.594192611714},
                {12514.461355144037, 901.541173972023},
                {13485.991513427225, 971.530158283188},
                {14532.944082764946, 1046.952569337722},
                {15661.174300939353, 1128.230218174407},
                {16876.991963058545, 1215.817662119192},
                {18187.196710023113, 1310.204746964568},
                {19599.116056528047, 1411.919346504934},
                {21120.646371277267, 1521.530314749220}});
  checkResults(investment.calculateWithMonthlyDeposits(),
               {{13901.038092515511, 901.038092515511},
                {18104.923910389371, 1203.885817873860},
                {22635.168309598787, 1530.244399209416},
                {27517.107354971804, 1881.939045373017},
                {32778.044015893855, 2260.936660922051},
                {38447.400862220250, 2669.356846326395},
                {44556.884614369190, 3109.483752148940},
                {51140.663467866142, 3583.778853496952},
                {58235.558184053436, 4094.894716187294},
                {65881.248015668266, 4645.689831614830}});
}

TEST(TwelvePercentWithNoDepositMatchesBothReports) {
  const Investment investment(5000.0, 0.0, 12.0, 4);
  const std::vector<ExpectedRow> expected = {
      {5634.125150659849, 634.125150659849},
      {6348.673242659572, 714.548091999724},
      {7153.843917957903, 805.170675298330},
      {8061.130388412322, 907.286470454419}};
  checkResults(investment.calculateWithoutMonthlyDeposits(), expected);
  checkResults(investment.calculateWithMonthlyDeposits(), expected);
  // with no deposit the two reports should be the exact same numbers
  checkIdentical(investment.calculateWithMonthlyDeposits(),
                 investment.calculateWithoutMonthlyDeposits());
}

TEST(DepositOnlyGrowthFromZeroStart) {
  const Investment investment(0.0, 100.0, 3.0, 3);
  checkResults(investment.calculateWithMonthlyDeposits(),
               {{1219.679872231644, 19.679872231644},
                {2476.457474905357, 56.777602673713},
                {3771.461170991855, 95.003696086498}});
  // nothing invested and no deposits means nothing ever grows
  checkResults(investment.calculateWithoutMonthlyDeposits(),
               {{0.0, 0.0}, {0.0, 0.0}, {0.0, 0.0}});
}

TEST(ZeroInterestOnlyAddsDeposits) {
  const Investment investment(1000.0, 100.0, 0.0, 12);

  const std::vector<YearlyResult> without =
      investment.calculateWithoutMonthlyDeposits();
  CHECK_EQ(without.size(), std::size_t{12});
  for (const YearlyResult &result : without) {
    CHECK_EQ(result.yearEndBalance, 1000.0);
    CHECK_EQ(result.yearEndInterest, 0.0);
  }

  const std::vector<YearlyResult> with =
      investment.calculateWithMonthlyDeposits();
  CHECK_EQ(with.size(), std::size_t{12});
  for (const YearlyResult &result : with) {
    CHECK_EQ(result.yearEndBalance, 1000.0 + 1200.0 * result.year);
    CHECK_EQ(result.yearEndInterest, 0.0);
  }
}

TEST(WithoutDepositsIgnoresTheMonthlyDeposit) {
  checkIdentical(
      Investment(5000.0, 999.0, 12.0, 4).calculateWithoutMonthlyDeposits(),
      Investment(5000.0, 0.0, 12.0, 4).calculateWithoutMonthlyDeposits());
}

TEST(MatchesOriginalAlgorithmBitForBit) {
  const double initialAmounts[] = {0.0, 1.0, 1234.56, 1000000000.0};
  const double deposits[] = {0.0, 50.0, 333.33, 1000000000.0};
  const double rates[] = {0.0, 0.01, 5.0, 7.25, 100.0};

  for (double initialAmount : initialAmounts) {
    for (double deposit : deposits) {
      for (double rate : rates) {
        const Investment investment(initialAmount, deposit, rate, 30);
        checkIdentical(investment.calculateWithMonthlyDeposits(),
                       originalAlgorithm(initialAmount, deposit, rate, 30));
        checkIdentical(investment.calculateWithoutMonthlyDeposits(),
                       originalAlgorithmNoDeposit(initialAmount, rate, 30));
      }
    }
  }
}

TEST(EveryYearAddsDepositsPlusInterest) {
  const Investment investment(10000.0, 250.0, 7.5, 40);
  checkYearInvariant(investment.calculateWithMonthlyDeposits(), 10000.0, 250.0);
  checkYearInvariant(investment.calculateWithoutMonthlyDeposits(), 10000.0,
                     0.0);

  const Investment smallInvestment(1.0, 50.0, 5.0, 5);
  checkYearInvariant(smallInvestment.calculateWithMonthlyDeposits(), 1.0, 50.0);
}

TEST(ZeroYearsGivesNoResults) {
  const Investment investment(1000.0, 100.0, 5.0, 0);
  CHECK(investment.calculateWithoutMonthlyDeposits().empty());
  CHECK(investment.calculateWithMonthlyDeposits().empty());
}

TEST(NegativeYearsGivesNoResults) {
  Investment investment(1000.0, 100.0, 5.0, 3);
  investment.setNumberOfYears(-5);
  CHECK(investment.calculateWithoutMonthlyDeposits().empty());
  CHECK(investment.calculateWithMonthlyDeposits().empty());

  investment.setNumberOfYears(std::numeric_limits<int>::min());
  CHECK(investment.calculateWithMonthlyDeposits().empty());
}

TEST(OneResultPerYearNumberedFromOne) {
  const Investment investment(100.0, 10.0, 4.0, 100);
  const std::vector<YearlyResult> results =
      investment.calculateWithMonthlyDeposits();
  CHECK_EQ(results.size(), std::size_t{100});
  for (std::size_t index = 0; index < results.size(); ++index) {
    CHECK_EQ(results[index].year, static_cast<int>(index) + 1);
  }
}

TEST(LargestAllowedInputsStayFinite) {
  const Investment investment(kMaxCurrencyAmount, kMaxCurrencyAmount,
                              kMaxAnnualInterestPercent, kMaxYears);

  const std::vector<YearlyResult> without =
      investment.calculateWithoutMonthlyDeposits();
  const std::vector<YearlyResult> with =
      investment.calculateWithMonthlyDeposits();
  CHECK_EQ(without.size(), static_cast<std::size_t>(kMaxYears));
  CHECK_EQ(with.size(), static_cast<std::size_t>(kMaxYears));

  double previousBalance = kMaxCurrencyAmount;
  for (const YearlyResult &result : with) {
    CHECK(std::isfinite(result.yearEndBalance));
    CHECK(std::isfinite(result.yearEndInterest));
    CHECK(result.yearEndBalance > previousBalance);
    previousBalance = result.yearEndBalance;
  }
  for (const YearlyResult &result : without) {
    CHECK(std::isfinite(result.yearEndBalance));
    CHECK(std::isfinite(result.yearEndInterest));
  }

  // printing the biggest case should work too
  std::ostringstream out;
  investment.displayWithMonthlyDeposits(out);
  CHECK(out.str().find("inf") == std::string::npos);
  CHECK(out.str().find("nan") == std::string::npos);
}

// ---------------------------------------------------------------------------
// report output
// ---------------------------------------------------------------------------

TEST(ReportWithoutDepositsMatchesExpectedText) {
  const Investment investment(1.0, 50.0, 5.0, 5);
  std::ostringstream out;
  investment.displayWithoutMonthlyDeposits(out);
  CHECK_EQ(out.str(), kExpectedReportWithout);
}

TEST(ReportWithDepositsMatchesExpectedText) {
  const Investment investment(1.0, 50.0, 5.0, 5);
  std::ostringstream out;
  investment.displayWithMonthlyDeposits(out);
  CHECK_EQ(out.str(), kExpectedReportWith);
}

TEST(BothReportsBackToBackMatchTheAppOutput) {
  // same order main uses, which used to leave the second title left aligned
  const Investment investment(1.0, 50.0, 5.0, 5);
  std::ostringstream out;
  investment.displayWithoutMonthlyDeposits(out);
  out << std::endl;
  investment.displayWithMonthlyDeposits(out);
  CHECK_EQ(out.str(), kExpectedReportWithout + "\n" + kExpectedReportWith);
}

TEST(TitleIsRightAlignedEvenIfTheStreamWasLeftAligned) {
  const Investment investment(1.0, 50.0, 5.0, 5);
  std::ostringstream out;
  out << std::left;
  investment.displayWithMonthlyDeposits(out);
  CHECK_EQ(out.str(), kExpectedReportWith);
}

TEST(ReportIgnoresCallerFormatting) {
  // a caller that left odd formatting on the stream still gets the same report
  const Investment investment(1.0, 50.0, 5.0, 5);
  std::ostringstream out;
  out << std::scientific << std::setprecision(9) << std::setfill('#')
      << std::left << std::showpos << std::uppercase;
  investment.displayWithMonthlyDeposits(out);
  CHECK_EQ(out.str(), kExpectedReportWith);
}

namespace {

// splits report text into its lines (without the newline characters)
std::vector<std::string> splitLines(const std::string &t_text) {
  std::vector<std::string> lines;
  std::istringstream stream(t_text);
  std::string line;
  while (std::getline(stream, line)) {
    lines.push_back(line);
  }
  return lines;
}

// checks that every data row of a report has the same width, that its
// interest "$ " sits at the same column on every row, and that the ===
// and --- lines are exactly as wide as the rows plus the usual 6 spaces
void checkReportColumnsLineUp(const std::string &t_report,
                              std::size_t t_expectedRows) {
  const std::vector<std::string> lines = splitLines(t_report);
  // blank line, ===, title, ===, column labels, ---, then the rows
  CHECK_EQ(lines.size(), t_expectedRows + 6);
  if (lines.size() != t_expectedRows + 6) {
    return;
  }

  const std::size_t tableWidth = lines[1].length();
  CHECK_EQ(lines[1], std::string(tableWidth, '='));
  CHECK_EQ(lines[3], std::string(tableWidth, '='));
  CHECK_EQ(lines[5], std::string(tableWidth, '-'));

  const std::size_t rowWidth = lines[6].length();
  const std::size_t interestSign = lines[6].rfind("$ ");
  CHECK_EQ(tableWidth, rowWidth + 6);
  for (std::size_t row = 6; row < lines.size(); ++row) {
    CHECK_EQ(lines[row].length(), rowWidth);
    CHECK_EQ(lines[row].rfind("$ "), interestSign);
    // the balance "$ " never moves
    CHECK_EQ(lines[row].find("$ "), static_cast<std::size_t>(21));
  }

  // the interest label sits in the same spot over the interest column as
  // in the normal 66 wide table, where it ends 16 characters after the "$ "
  CHECK_EQ(lines[4].length(), interestSign + 16);
}

} // namespace

TEST(NormalReportKeepsTheOriginalWidth) {
  const Investment investment(1.0, 50.0, 5.0, 5);
  std::ostringstream out;
  investment.displayWithMonthlyDeposits(out);
  const std::vector<std::string> lines = splitLines(out.str());
  CHECK_EQ(lines.at(1).length(), static_cast<std::size_t>(66));
  checkReportColumnsLineUp(out.str(), 5);
}

TEST(HugeValuesWidenTheColumnsSoTheyStillLineUp) {
  // the largest inputs the app allows print values over 50 digits long
  const Investment investment(kMaxCurrencyAmount, kMaxCurrencyAmount,
                              kMaxAnnualInterestPercent, kMaxYears);
  std::ostringstream with;
  investment.displayWithMonthlyDeposits(with);
  checkReportColumnsLineUp(with.str(), static_cast<std::size_t>(kMaxYears));

  std::ostringstream without;
  investment.displayWithoutMonthlyDeposits(without);
  checkReportColumnsLineUp(without.str(), static_cast<std::size_t>(kMaxYears));

  // the table really did get wider than the normal 66 characters
  CHECK(splitLines(with.str()).at(1).length() > 66);

  // and the title is still centered in the wider table
  const std::vector<std::string> lines = splitLines(with.str());
  const std::string title =
      "Balance and Interest With Additional Monthly Deposits";
  const std::size_t padding = (lines.at(1).length() - title.length()) / 2;
  CHECK_EQ(lines.at(2), std::string(padding, ' ') + title);
}

TEST(OnlyTheColumnThatOverflowsGetsWider) {
  // a balance just over 12 characters but small interest: only the balance
  // column grows, so the interest column moves right by the same amount
  const Investment investment(123456789012.0, 0.0, 0.0, 2);
  std::ostringstream out;
  investment.displayWithMonthlyDeposits(out);
  const std::vector<std::string> lines = splitLines(out.str());
  // "123456789012.00" is 15 characters, 3 more than normal
  CHECK_EQ(lines.at(1).length(), static_cast<std::size_t>(66 + 3));
  CHECK_EQ(lines.at(6).rfind("$ "), static_cast<std::size_t>(46 + 3));
  checkReportColumnsLineUp(out.str(), 2);
}

TEST(EmptyReportPrintsOnlyTheHeader) {
  const Investment investment(1.0, 50.0, 5.0, 0);
  std::ostringstream out;
  investment.displayWithMonthlyDeposits(out);
  CHECK_EQ(out.str(), kExpectedEmptyReportWith);
}

TEST(DisplayRestoresStreamState) {
  const Investment investment(1.0, 50.0, 5.0, 5);
  std::ostringstream out;
  out << std::scientific << std::setprecision(3) << std::setfill('#')
      << std::left;

  const std::ios_base::fmtflags flagsBefore = out.flags();
  const char fillBefore = out.fill();
  const std::streamsize precisionBefore = out.precision();

  investment.displayWithoutMonthlyDeposits(out);
  CHECK(out.flags() == flagsBefore);
  CHECK_EQ(out.fill(), fillBefore);
  CHECK_EQ(out.precision(), precisionBefore);

  investment.displayWithMonthlyDeposits(out);
  CHECK(out.flags() == flagsBefore);
  CHECK_EQ(out.fill(), fillBefore);
  CHECK_EQ(out.precision(), precisionBefore);

  // the caller's own formatting still works afterwards
  std::ostringstream after;
  after.flags(out.flags());
  after.fill(out.fill());
  after.precision(out.precision());
  after << std::setw(12) << 1.5;
  CHECK_EQ(after.str(), std::string("1.500e+00###"));
}

TEST(DisplayLeavesDefaultStreamUntouched) {
  const Investment investment(1.0, 50.0, 5.0, 5);
  std::ostringstream out;
  const std::ios_base::fmtflags flagsBefore = out.flags();

  investment.displayWithMonthlyDeposits(out);
  CHECK(out.flags() == flagsBefore);
  CHECK_EQ(out.fill(), ' ');
  CHECK_EQ(out.precision(), std::streamsize{6});

  // default formatting for doubles is still in effect (not fixed)
  std::ostringstream after;
  after.flags(out.flags());
  after << 0.5;
  CHECK_EQ(after.str(), std::string("0.5"));
}

TEST(DisplayDefaultsToStandardOutput) {
  const Investment investment(1.0, 50.0, 5.0, 5);
  std::string captured;
  {
    CoutCapture capture;
    investment.displayWithoutMonthlyDeposits();
    investment.displayWithMonthlyDeposits();
    captured = capture.text();
  }
  CHECK_EQ(captured, kExpectedReportWithout + kExpectedReportWith);
}

// ---------------------------------------------------------------------------
// parseNonNegativeDouble
// ---------------------------------------------------------------------------

TEST(ParseDoubleAcceptsValidNumbers) {
  CHECK_EQ(parseNonNegativeDouble("1000", kMaxCurrencyAmount), 1000.0);
  CHECK_EQ(parseNonNegativeDouble("0", kMaxCurrencyAmount), 0.0);
  CHECK_EQ(parseNonNegativeDouble("0.5", kMaxCurrencyAmount), 0.5);
  CHECK_EQ(parseNonNegativeDouble("42.25", kMaxCurrencyAmount), 42.25);
  CHECK_EQ(parseNonNegativeDouble(".75", kMaxCurrencyAmount), 0.75);
  CHECK_EQ(parseNonNegativeDouble("3.", kMaxCurrencyAmount), 3.0);
  CHECK_EQ(parseNonNegativeDouble("+3", kMaxCurrencyAmount), 3.0);
  CHECK_EQ(parseNonNegativeDouble("1e3", kMaxCurrencyAmount), 1000.0);
  CHECK_EQ(parseNonNegativeDouble("5", kMaxAnnualInterestPercent), 5.0);
}

TEST(ParseDoubleAllowsSurroundingWhitespace) {
  CHECK_EQ(parseNonNegativeDouble("  42.25  ", kMaxCurrencyAmount), 42.25);
  CHECK_EQ(parseNonNegativeDouble("\t7\t", kMaxCurrencyAmount), 7.0);
  // a Windows line ending left on the line
  CHECK_EQ(parseNonNegativeDouble("50\r", kMaxCurrencyAmount), 50.0);
  CHECK_EQ(parseNonNegativeDouble(" \t 1 \r\n", kMaxCurrencyAmount), 1.0);
}

TEST(ParseDoubleTurnsNegativeZeroIntoZero) {
  const double value = parseNonNegativeDouble("-0", kMaxCurrencyAmount);
  CHECK_EQ(value, 0.0);
  CHECK(!std::signbit(value));
  CHECK(!std::signbit(parseNonNegativeDouble("-0.0", kMaxCurrencyAmount)));
}

TEST(ParseDoubleRejectsEmptyInput) {
  const std::string message = "Input was not a valid number.";
  CHECK_THROWS_WITH(parseNonNegativeDouble("", kMaxCurrencyAmount),
                    std::runtime_error, message);
  CHECK_THROWS_WITH(parseNonNegativeDouble("   ", kMaxCurrencyAmount),
                    std::runtime_error, message);
  CHECK_THROWS_WITH(parseNonNegativeDouble("\t\r", kMaxCurrencyAmount),
                    std::runtime_error, message);
}

TEST(ParseDoubleRejectsGarbage) {
  const std::string message = "Input was not a valid number.";
  CHECK_THROWS_WITH(parseNonNegativeDouble("abc", kMaxCurrencyAmount),
                    std::runtime_error, message);
  CHECK_THROWS_WITH(parseNonNegativeDouble("$100", kMaxCurrencyAmount),
                    std::runtime_error, message);
  CHECK_THROWS_WITH(parseNonNegativeDouble(".", kMaxCurrencyAmount),
                    std::runtime_error, message);
  CHECK_THROWS_WITH(parseNonNegativeDouble("-", kMaxCurrencyAmount),
                    std::runtime_error, message);
}

TEST(ParseDoubleRejectsTrailingJunk) {
  const std::string message = "Input was not a valid number.";
  CHECK_THROWS_WITH(parseNonNegativeDouble("12abc", kMaxCurrencyAmount),
                    std::runtime_error, message);
  CHECK_THROWS_WITH(parseNonNegativeDouble("12 34", kMaxCurrencyAmount),
                    std::runtime_error, message);
  CHECK_THROWS_WITH(parseNonNegativeDouble("1.2.3", kMaxCurrencyAmount),
                    std::runtime_error, message);
  CHECK_THROWS_WITH(parseNonNegativeDouble("100%", kMaxAnnualInterestPercent),
                    std::runtime_error, message);
  CHECK_THROWS_WITH(parseNonNegativeDouble("1,000", kMaxCurrencyAmount),
                    std::runtime_error, message);
}

TEST(ParseDoubleRejectsNanAndInfinity) {
  const std::string message = "Input was not a valid number.";
  CHECK_THROWS_WITH(parseNonNegativeDouble("nan", kMaxCurrencyAmount),
                    std::runtime_error, message);
  CHECK_THROWS_WITH(parseNonNegativeDouble("NaN", kMaxCurrencyAmount),
                    std::runtime_error, message);
  CHECK_THROWS_WITH(parseNonNegativeDouble("inf", kMaxCurrencyAmount),
                    std::runtime_error, message);
  CHECK_THROWS_WITH(parseNonNegativeDouble("-inf", kMaxCurrencyAmount),
                    std::runtime_error, message);
  CHECK_THROWS_WITH(parseNonNegativeDouble("infinity", kMaxCurrencyAmount),
                    std::runtime_error, message);
  // too big to be a double at all
  CHECK_THROWS_WITH(parseNonNegativeDouble("1e999", kMaxCurrencyAmount),
                    std::runtime_error, message);
}

TEST(ParseDoubleRejectsNegatives) {
  const std::string message = "Value cannot be negative.";
  CHECK_THROWS_WITH(parseNonNegativeDouble("-5", kMaxCurrencyAmount),
                    std::runtime_error, message);
  CHECK_THROWS_WITH(parseNonNegativeDouble("-0.01", kMaxCurrencyAmount),
                    std::runtime_error, message);
  CHECK_THROWS_WITH(parseNonNegativeDouble("  -100  ", kMaxCurrencyAmount),
                    std::runtime_error, message);
}

TEST(ParseDoubleAcceptsValueAtMax) {
  CHECK_EQ(parseNonNegativeDouble("1000000000", kMaxCurrencyAmount),
           kMaxCurrencyAmount);
  CHECK_EQ(parseNonNegativeDouble("1e9", kMaxCurrencyAmount),
           kMaxCurrencyAmount);
  CHECK_EQ(parseNonNegativeDouble("100", kMaxAnnualInterestPercent),
           kMaxAnnualInterestPercent);
}

TEST(ParseDoubleRejectsValueOverMax) {
  CHECK_THROWS_WITH(parseNonNegativeDouble("1000000000.01", kMaxCurrencyAmount),
                    std::runtime_error,
                    "Value cannot be greater than 1000000000.");
  CHECK_THROWS_WITH(parseNonNegativeDouble("1e300", kMaxCurrencyAmount),
                    std::runtime_error,
                    "Value cannot be greater than 1000000000.");
  CHECK_THROWS_WITH(parseNonNegativeDouble("100.5", kMaxAnnualInterestPercent),
                    std::runtime_error, "Value cannot be greater than 100.");
  CHECK_THROWS_WITH(parseNonNegativeDouble("3", 2.5), std::runtime_error,
                    "Value cannot be greater than 2.5.");
}

// ---------------------------------------------------------------------------
// parsePositiveInt
// ---------------------------------------------------------------------------

TEST(ParseIntAcceptsValidNumbers) {
  CHECK_EQ(parsePositiveInt("5", kMaxYears), 5);
  CHECK_EQ(parsePositiveInt("1", kMaxYears), 1);
  CHECK_EQ(parsePositiveInt("+7", kMaxYears), 7);
  CHECK_EQ(parsePositiveInt("007", kMaxYears), 7);
  CHECK_EQ(parsePositiveInt("2147483647", std::numeric_limits<int>::max()),
           std::numeric_limits<int>::max());
}

TEST(ParseIntAllowsSurroundingWhitespace) {
  CHECK_EQ(parsePositiveInt("  12  ", kMaxYears), 12);
  CHECK_EQ(parsePositiveInt("\t3\r", kMaxYears), 3);
}

TEST(ParseIntAcceptsValueAtMax) {
  CHECK_EQ(parsePositiveInt("100", kMaxYears), kMaxYears);
}

TEST(ParseIntRejectsValueOverMax) {
  CHECK_THROWS_WITH(parsePositiveInt("101", kMaxYears), std::runtime_error,
                    "Value cannot be greater than 100.");
  CHECK_THROWS_WITH(parsePositiveInt("2147483647", kMaxYears),
                    std::runtime_error, "Value cannot be greater than 100.");
  CHECK_THROWS_WITH(parsePositiveInt("11", 10), std::runtime_error,
                    "Value cannot be greater than 10.");
}

TEST(ParseIntRejectsZeroAndNegatives) {
  const std::string message = "Value must be greater than zero.";
  CHECK_THROWS_WITH(parsePositiveInt("0", kMaxYears), std::runtime_error,
                    message);
  CHECK_THROWS_WITH(parsePositiveInt("-0", kMaxYears), std::runtime_error,
                    message);
  CHECK_THROWS_WITH(parsePositiveInt("-3", kMaxYears), std::runtime_error,
                    message);
  CHECK_THROWS_WITH(parsePositiveInt("-2147483648", kMaxYears),
                    std::runtime_error, message);
}

TEST(ParseIntRejectsEmptyAndGarbage) {
  const std::string message = "Input was not a valid integer.";
  CHECK_THROWS_WITH(parsePositiveInt("", kMaxYears), std::runtime_error,
                    message);
  CHECK_THROWS_WITH(parsePositiveInt("   ", kMaxYears), std::runtime_error,
                    message);
  CHECK_THROWS_WITH(parsePositiveInt("abc", kMaxYears), std::runtime_error,
                    message);
  CHECK_THROWS_WITH(parsePositiveInt("-", kMaxYears), std::runtime_error,
                    message);
  CHECK_THROWS_WITH(parsePositiveInt("ten", kMaxYears), std::runtime_error,
                    message);
}

TEST(ParseIntRejectsDecimalsAndTrailingJunk) {
  const std::string message = "Input was not a valid integer.";
  CHECK_THROWS_WITH(parsePositiveInt("12.5", kMaxYears), std::runtime_error,
                    message);
  CHECK_THROWS_WITH(parsePositiveInt("12.0", kMaxYears), std::runtime_error,
                    message);
  CHECK_THROWS_WITH(parsePositiveInt("1e2", kMaxYears), std::runtime_error,
                    message);
  CHECK_THROWS_WITH(parsePositiveInt("12abc", kMaxYears), std::runtime_error,
                    message);
  CHECK_THROWS_WITH(parsePositiveInt("1 2", kMaxYears), std::runtime_error,
                    message);
  CHECK_THROWS_WITH(parsePositiveInt("0x10", kMaxYears), std::runtime_error,
                    message);
}

TEST(ParseIntRejectsOverflow) {
  const std::string message = "Input was not a valid integer.";
  // one past the largest int
  CHECK_THROWS_WITH(parsePositiveInt("2147483648", kMaxYears),
                    std::runtime_error, message);
  // one past the smallest int
  CHECK_THROWS_WITH(parsePositiveInt("-2147483649", kMaxYears),
                    std::runtime_error, message);
  // too big even for a long long
  CHECK_THROWS_WITH(parsePositiveInt("99999999999999999999", kMaxYears),
                    std::runtime_error, message);
  CHECK_THROWS_WITH(parsePositiveInt("-99999999999999999999", kMaxYears),
                    std::runtime_error, message);
}

// ---------------------------------------------------------------------------
// isYesResponse
// ---------------------------------------------------------------------------

TEST(YesResponsesStartWithY) {
  CHECK(isYesResponse("y"));
  CHECK(isYesResponse("Y"));
  CHECK(isYesResponse("yes"));
  CHECK(isYesResponse("Yes please"));
  CHECK(isYesResponse("  y"));
  CHECK(isYesResponse("\ty\r"));
  CHECK(isYesResponse("yn"));
}

TEST(EverythingElseIsNo) {
  CHECK(!isYesResponse("n"));
  CHECK(!isYesResponse("N"));
  CHECK(!isYesResponse("no"));
  CHECK(!isYesResponse(""));
  CHECK(!isYesResponse("   "));
  CHECK(!isYesResponse("\r"));
  CHECK(!isYesResponse("x y"));
  CHECK(!isYesResponse(" n y"));
  CHECK(!isYesResponse("1"));
}

// ---------------------------------------------------------------------------
// second set of reference values, worked out separately (exact fractions,
// rounded to 10 decimal places) as a cross check on the ones above
// ---------------------------------------------------------------------------

namespace {

// |actual - expected| <= max(1e-9, 1e-12 * |expected|)
void checkCloseToReference(double t_actual, double t_expected) {
  const double tolerance = std::fmax(1e-9, 1e-12 * std::fabs(t_expected));
  CHECK_NEAR(t_actual, t_expected, tolerance);
}

} // namespace

TEST(CrossCheckThreeAndAQuarterPercent) {
  const Investment investment(10000.0, 250.0, 3.25, 10);
  const std::vector<YearlyResult> without =
      investment.calculateWithoutMonthlyDeposits();
  const std::vector<YearlyResult> with =
      investment.calculateWithMonthlyDeposits();
  CHECK_EQ(without.size(), std::size_t{10});
  CHECK_EQ(with.size(), std::size_t{10});
  if (without.size() != 10 || with.size() != 10) {
    return;
  }

  checkCloseToReference(without[0].yearEndBalance, 10329.8851181059);
  checkCloseToReference(without[0].yearEndInterest, 329.8851181059);
  checkCloseToReference(without[4].yearEndBalance, 11761.8993339883);
  checkCloseToReference(without[4].yearEndInterest, 375.6165249255);
  checkCloseToReference(without[9].yearEndBalance, 13834.2275942874);
  checkCloseToReference(without[9].yearEndInterest, 441.7963754356);

  checkCloseToReference(with[0].yearEndBalance, 13383.2256439591);
  checkCloseToReference(with[0].yearEndInterest, 383.2256439591);
  checkCloseToReference(with[4].yearEndBalance, 28069.6329772298);
  checkCloseToReference(with[4].yearEndInterest, 852.2363988992);
  checkCloseToReference(with[9].yearEndBalance, 49322.9533852590);
  checkCloseToReference(with[9].yearEndInterest, 1530.9616734578);
}

TEST(CrossCheckSampleRunAtTenDecimals) {
  const Investment investment(1.0, 50.0, 5.0, 5);
  const std::vector<YearlyResult> without =
      investment.calculateWithoutMonthlyDeposits();
  const std::vector<YearlyResult> with =
      investment.calculateWithMonthlyDeposits();
  CHECK_EQ(without.size(), std::size_t{5});
  CHECK_EQ(with.size(), std::size_t{5});
  if (without.size() != 5 || with.size() != 5) {
    return;
  }
  checkCloseToReference(without[4].yearEndBalance, 1.2833586785);
  checkCloseToReference(without[4].yearEndInterest, 0.0624633235);
  checkCloseToReference(with[4].yearEndBalance, 3415.7554346458);
  checkCloseToReference(with[4].yearEndInterest, 152.7455112345);
}

TEST(LargestAllowedInputsMatchReferenceAtYearOneHundred) {
  const Investment investment(kMaxCurrencyAmount, kMaxCurrencyAmount,
                              kMaxAnnualInterestPercent, kMaxYears);
  const std::vector<YearlyResult> without =
      investment.calculateWithoutMonthlyDeposits();
  const std::vector<YearlyResult> with =
      investment.calculateWithMonthlyDeposits();
  CHECK_EQ(without.size(), std::size_t{100});
  CHECK_EQ(with.size(), std::size_t{100});
  if (without.size() != 100 || with.size() != 100) {
    return;
  }
  // relative tolerance only, one unit in the last place here is about 1e36
  checkCloseToReference(without[99].yearEndBalance, 5.1823591942172530e50);
  checkCloseToReference(without[99].yearEndInterest, 3.1990873977725693e50);
  checkCloseToReference(with[99].yearEndBalance, 7.2553028719041542e51);
  checkCloseToReference(with[99].yearEndInterest, 4.4787223568815970e51);
}

TEST(AllZeroInputsGivePlainZeros) {
  const Investment investment(0.0, 0.0, 7.5, 2);
  for (const YearlyResult &result : investment.calculateWithMonthlyDeposits()) {
    CHECK_EQ(result.yearEndBalance, 0.0);
    CHECK_EQ(result.yearEndInterest, 0.0);
    CHECK(!std::signbit(result.yearEndBalance));
    CHECK(!std::signbit(result.yearEndInterest));
  }
  std::ostringstream out;
  investment.displayWithoutMonthlyDeposits(out);
  CHECK(out.str().find("-0.00") == std::string::npos);
}

// ---------------------------------------------------------------------------
// more parser edge cases (these are the ones where standard libraries
// disagree, so the parser checks the text itself before converting it)
// ---------------------------------------------------------------------------

TEST(ParseDoubleAcceptsExponentForms) {
  CHECK_EQ(parseNonNegativeDouble("1E3", kMaxCurrencyAmount), 1000.0);
  CHECK_EQ(parseNonNegativeDouble("1e+3", kMaxCurrencyAmount), 1000.0);
  CHECK_EQ(parseNonNegativeDouble("2.5e-1", kMaxCurrencyAmount), 0.25);
  CHECK_EQ(parseNonNegativeDouble("00012", kMaxCurrencyAmount), 12.0);
  CHECK_EQ(parseNonNegativeDouble("100.0", kMaxAnnualInterestPercent), 100.0);
  CHECK_EQ(parseNonNegativeDouble("0000000000000000000000000000000000000001",
                                  kMaxCurrencyAmount),
           1.0);
}

TEST(ParseDoubleRejectsBrokenExponentsAndSigns) {
  const std::string message = "Input was not a valid number.";
  const char *const badInputs[] = {"1e",  "1e+", "e5",  "1e5.5", "1e 5",
                                   "+",   "++5", "+-5", "+ 5",   "- 5",
                                   "..5", "5..", "1-2", "5-",    "1_000",
                                   "5$",  "1d3", "1f",  "5L",    "abc12"};
  for (const char *input : badInputs) {
    CHECK_THROWS_WITH(parseNonNegativeDouble(input, kMaxCurrencyAmount),
                      std::runtime_error, message);
  }
}

TEST(ParseDoubleRejectsHexAndSpecialValuesOnEveryPlatform) {
  const std::string message = "Input was not a valid number.";
  const char *const badInputs[] = {"0x10", "0X1F",   "0x1p3",    "nan(1)",
                                   "+inf", "INF",    "Infinity", "-nan",
                                   "-inf", "-1e309", "1e309"};
  for (const char *input : badInputs) {
    CHECK_THROWS_WITH(parseNonNegativeDouble(input, kMaxCurrencyAmount),
                      std::runtime_error, message);
  }
  // 400 nines is finite text but far too big for a double
  CHECK_THROWS_WITH(
      parseNonNegativeDouble(std::string(400, '9'), kMaxCurrencyAmount),
      std::runtime_error, message);
}

TEST(ParseDoubleTreatsUnderflowAsZeroOnEveryPlatform) {
  // values too small for a double round down to zero (or a denormal) the
  // same way on every standard library instead of being rejected on some
  const char *const tinyInputs[] = {"1e-400", "4.9e-324", "0.0e-999"};
  for (const char *input : tinyInputs) {
    const double value = parseNonNegativeDouble(input, kMaxCurrencyAmount);
    CHECK(value >= 0.0);
    CHECK(value < 1e-300);
    CHECK(!std::signbit(value));
  }
  CHECK(!std::signbit(parseNonNegativeDouble("-1e-400", kMaxCurrencyAmount)));
}

TEST(ParseDoubleRejectsEmbeddedNulAndNonAsciiText) {
  const std::string message = "Input was not a valid number.";
  CHECK_THROWS_WITH(
      parseNonNegativeDouble(std::string("5\0junk", 6), kMaxCurrencyAmount),
      std::runtime_error, message);
  CHECK_THROWS_WITH(
      parseNonNegativeDouble(std::string("5\0", 2), kMaxCurrencyAmount),
      std::runtime_error, message);
  // a UTF-8 no-break space before the number
  CHECK_THROWS_WITH(parseNonNegativeDouble("\xC2\xA0"
                                           "5",
                                           kMaxCurrencyAmount),
                    std::runtime_error, message);
  // a full-width digit five
  CHECK_THROWS_WITH(parseNonNegativeDouble("\xEF\xBC\x95", kMaxCurrencyAmount),
                    std::runtime_error, message);
}

TEST(ParseDoubleMoreRangeChecks) {
  CHECK_THROWS_WITH(parseNonNegativeDouble("-1e9", kMaxCurrencyAmount),
                    std::runtime_error, "Value cannot be negative.");
  CHECK_THROWS_WITH(parseNonNegativeDouble("1000000001", kMaxCurrencyAmount),
                    std::runtime_error,
                    "Value cannot be greater than 1000000000.");
  CHECK_THROWS_WITH(parseNonNegativeDouble("1e10", kMaxCurrencyAmount),
                    std::runtime_error,
                    "Value cannot be greater than 1000000000.");
  CHECK_THROWS_WITH(
      parseNonNegativeDouble(std::string(30, '9'), kMaxCurrencyAmount),
      std::runtime_error, "Value cannot be greater than 1000000000.");
  CHECK_THROWS_WITH(parseNonNegativeDouble("100.01", kMaxAnnualInterestPercent),
                    std::runtime_error, "Value cannot be greater than 100.");
  CHECK_THROWS_WITH(parseNonNegativeDouble("1", 0.1), std::runtime_error,
                    "Value cannot be greater than 0.1.");
}

TEST(ParseIntMoreEdgeCases) {
  CHECK_EQ(parsePositiveInt("010", kMaxYears), 10); // decimal, never octal
  CHECK_EQ(parsePositiveInt("\t7\n", kMaxYears), 7);
  CHECK_EQ(parsePositiveInt("1", 1), 1);
  CHECK_THROWS_WITH(parsePositiveInt("2", 1), std::runtime_error,
                    "Value cannot be greater than 1.");

  const char *const zeroInputs[] = {"00", "+0", "-0", "-5"};
  for (const char *input : zeroInputs) {
    CHECK_THROWS_WITH(parsePositiveInt(input, kMaxYears), std::runtime_error,
                      "Value must be greater than zero.");
  }

  const char *const badInputs[] = {
      "+",  "++5", "+-5", "5.",    ".5",    "1E2",     "5.0",        "- 5",
      "\r", "nan", "inf", "1,000", "12 34", "5 years", "2147483647x"};
  for (const char *input : badInputs) {
    CHECK_THROWS_WITH(parsePositiveInt(input, kMaxYears), std::runtime_error,
                      "Input was not a valid integer.");
  }
  CHECK_THROWS_WITH(parsePositiveInt(std::string("5\0", 2), kMaxYears),
                    std::runtime_error, "Input was not a valid integer.");
  CHECK_THROWS_WITH(parsePositiveInt("\xEF\xBC\x95", kMaxYears),
                    std::runtime_error, "Input was not a valid integer.");
}

TEST(YesResponseMoreEdgeCases) {
  CHECK(isYesResponse("\r\ny"));
  CHECK(isYesResponse("y\r"));
  CHECK(isYesResponse("yellow"));
  CHECK(isYesResponse("YES"));
  CHECK(isYesResponse("\v\fy"));
  CHECK(!isYesResponse("ny"));
  CHECK(!isYesResponse("1y"));
  CHECK(!isYesResponse("-y"));
  CHECK(!isYesResponse("'y'"));
  CHECK(!isYesResponse("\t"));
  CHECK(!isYesResponse("\xEF\xBD\x99")); // full-width y
  CHECK(!isYesResponse("\xC3\xBF"));
}

int main() { return airgead_test::runAllTests(); }
