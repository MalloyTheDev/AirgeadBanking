// ============================================================================
// Investment.cpp
// Author: Brendan
// Course: CS 210 - Programming Languages
// Description: This is where all the Investment class logic lives. Handles
//              the compound interest math and prints out the formatted
//              reports for the Airgead Banking app.
// ============================================================================

#include "Investment.h"
#include <iomanip> // need this for setw, setprecision, fixed
#include <ios>
#include <ostream>
#include <string>
#include <vector>

using namespace std;

namespace {

// saves a stream's flags, fill character and precision, and puts them
// back when it goes out of scope (even if something throws)
class StreamStateGuard {
public:
  explicit StreamStateGuard(ostream &t_stream)
      : m_stream(t_stream), m_flags(t_stream.flags()), m_fill(t_stream.fill()),
        m_precision(t_stream.precision()) {}

  ~StreamStateGuard() {
    m_stream.flags(m_flags);
    m_stream.fill(m_fill);
    m_stream.precision(m_precision);
  }

  StreamStateGuard(const StreamStateGuard &) = delete;
  StreamStateGuard &operator=(const StreamStateGuard &) = delete;

private:
  ostream &m_stream;
  ios_base::fmtflags m_flags;
  char m_fill;
  streamsize m_precision;
};

} // namespace

// default constructor - just zeros everything out
Investment::Investment() {
  m_initialAmount = 0.0;
  m_monthlyDeposit = 0.0;
  m_annualInterest = 0.0;
  m_numberOfYears = 0;
}

// constructor that takes all four values from the user
Investment::Investment(double t_initialAmount, double t_monthlyDeposit,
                       double t_annualInterest, int t_numberOfYears) {
  m_initialAmount = t_initialAmount;
  m_monthlyDeposit = t_monthlyDeposit;
  m_annualInterest = t_annualInterest;
  m_numberOfYears = t_numberOfYears;
}

// setters

void Investment::setInitialAmount(double t_initialAmount) {
  m_initialAmount = t_initialAmount;
}

void Investment::setMonthlyDeposit(double t_monthlyDeposit) {
  m_monthlyDeposit = t_monthlyDeposit;
}

void Investment::setAnnualInterest(double t_annualInterest) {
  m_annualInterest = t_annualInterest;
}

void Investment::setNumberOfYears(int t_numberOfYears) {
  m_numberOfYears = t_numberOfYears;
}

// getters

double Investment::getInitialAmount() const { return m_initialAmount; }

double Investment::getMonthlyDeposit() const { return m_monthlyDeposit; }

double Investment::getAnnualInterest() const { return m_annualInterest; }

int Investment::getNumberOfYears() const { return m_numberOfYears; }

// uses the formula from the assignment to get one month's interest
// (balance + deposit) * ((annualRate / 100) / 12)
double Investment::calculateMonthlyInterest(double t_balance,
                                            double t_deposit) const {
  return (t_balance + t_deposit) * ((m_annualInterest / 100.0) / 12.0);
}

// runs the month by month math and keeps one result per year
// with a deposit of 0.0 this gives exactly the same numbers as only
// adding the interest, since adding 0.0 to a nonzero number never changes it
vector<YearlyResult>
Investment::calculateYearlyResults(double t_deposit) const {
  vector<YearlyResult> results; // stays empty if years is zero or less

  double balance = m_initialAmount; // start with what they invested

  // counting from 0 with < means the counter never goes past the largest int
  // (year <= m_numberOfYears would overflow if m_numberOfYears was INT_MAX)
  for (int yearIndex = 0; yearIndex < m_numberOfYears; ++yearIndex) {
    const int year = yearIndex + 1;
    double yearInterest = 0.0; // tracks total interest for this year

    for (int month = 1; month <= 12; ++month) {
      // interest is based on balance + that months deposit
      double monthlyInterest = calculateMonthlyInterest(balance, t_deposit);
      yearInterest += monthlyInterest;
      balance += t_deposit + monthlyInterest; // add deposit and interest
    }

    results.push_back(YearlyResult{year, balance, yearInterest});
  }

  return results;
}

// growth WITHOUT any extra monthly deposits
// only the initial amount earns interest here
vector<YearlyResult> Investment::calculateWithoutMonthlyDeposits() const {
  return calculateYearlyResults(0.0);
}

// growth WITH the monthly deposits included
// each month adds the deposit and interest to the balance
vector<YearlyResult> Investment::calculateWithMonthlyDeposits() const {
  return calculateYearlyResults(m_monthlyDeposit);
}

// prints the header section at the top of each report
void Investment::printReportHeader(ostream &t_out,
                                   const string &t_title) const {
  t_out << endl;
  t_out << setfill('=') << setw(66) << "=" << endl;
  t_out << setfill(' ');

  // figure out the padding so the title is centered
  // right has to be set here since a row before this may have left it on left
  int padding = (66 - static_cast<int>(t_title.length())) / 2;
  t_out << right << setw(padding + static_cast<int>(t_title.length()))
        << t_title << endl;

  t_out << setfill('=') << setw(66) << "=" << endl;
  t_out << setfill(' ');

  // column labels
  t_out << right << setw(8) << "Year" << setw(24) << "Year End Balance"
        << setw(30) << "Year End Earned Interest" << endl;

  // line under headers
  t_out << setfill('-') << setw(66) << "-" << endl;
  t_out << setfill(' ');
}

// prints one row of data (year number, balance, interest)
void Investment::printReportRow(ostream &t_out, int t_year, double t_balance,
                                double t_interest) const {
  t_out << right << setw(8) << t_year << setw(15) << "$ " << fixed
        << setprecision(2) << left << setw(12) << t_balance << right << setw(13)
        << "$ " << fixed << setprecision(2) << left << setw(12) << t_interest
        << endl;
}

// prints the header and then every year's row
// the guard puts the caller's stream formatting back when this returns
void Investment::printReport(ostream &t_out, const string &t_title,
                             const vector<YearlyResult> &t_results) const {
  StreamStateGuard streamGuard(t_out);

  // start from plain formatting so something the caller left on (like
  // showpos or scientific) cant change how the report looks
  t_out.flags(ios_base::dec);
  t_out.fill(' ');

  printReportHeader(t_out, t_title);

  for (const YearlyResult &result : t_results) {
    printReportRow(t_out, result.year, result.yearEndBalance,
                   result.yearEndInterest);
  }
}

// report for growth WITHOUT any extra monthly deposits
void Investment::displayWithoutMonthlyDeposits(ostream &t_out) const {
  printReport(t_out, "Balance and Interest Without Additional Monthly Deposits",
              calculateWithoutMonthlyDeposits());
}

// report for growth WITH the monthly deposits included
void Investment::displayWithMonthlyDeposits(ostream &t_out) const {
  printReport(t_out, "Balance and Interest With Additional Monthly Deposits",
              calculateWithMonthlyDeposits());
}
