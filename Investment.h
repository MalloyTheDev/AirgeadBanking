// ============================================================================
// Investment.h
// Author: Brendan
// Course: CS 210 - Programming Languages
// Description: Header for the Investment class, sets up everything I need
//              to calculate compound interest and show the reports.
// ============================================================================

#ifndef AIRGEAD_BANKING_INVESTMENT_H_
#define AIRGEAD_BANKING_INVESTMENT_H_

#include <iostream>
#include <ostream>
#include <string>
#include <vector>

// one row of a report: the year number and the totals at the end of it
struct YearlyResult {
  int year;               // which year this row is for (starts at 1)
  double yearEndBalance;  // balance after the last month of the year
  double yearEndInterest; // interest earned during just this year
};

class Investment {
public:
  Investment(); // default constructor

  // constructor that takes all the user input values
  Investment(double t_initialAmount, double t_monthlyDeposit,
             double t_annualInterest, int t_numberOfYears);

  // setters - lets me update each value individually if needed
  void setInitialAmount(double t_initialAmount);
  void setMonthlyDeposit(double t_monthlyDeposit);
  void setAnnualInterest(double t_annualInterest);
  void setNumberOfYears(int t_numberOfYears);

  // getters - return each member
  double getInitialAmount() const;
  double getMonthlyDeposit() const;
  double getAnnualInterest() const;
  int getNumberOfYears() const;

  // these two do the math and return one result per year
  // (an empty vector if the number of years is zero or less)
  std::vector<YearlyResult> calculateWithoutMonthlyDeposits() const;
  std::vector<YearlyResult> calculateWithMonthlyDeposits() const;

  // these two print each report using the results above
  // the stream's formatting is put back the way it was when they finish
  void displayWithoutMonthlyDeposits(std::ostream &t_out = std::cout) const;
  void displayWithMonthlyDeposits(std::ostream &t_out = std::cout) const;

private:
  double m_initialAmount;  // how much they start with
  double m_monthlyDeposit; // how much they put in each month
  double m_annualInterest; // yearly interest rate as a percent
  int m_numberOfYears;     // how many years to run the calculation

  // shared math for both reports, only the monthly deposit is different
  std::vector<YearlyResult> calculateYearlyResults(double t_deposit) const;

  // how wide the two money columns are for one report
  // normally 12 characters each, wider only when a value would not fit
  struct ReportLayout {
    int balanceWidth;
    int interestWidth;
  };

  // prints a whole report (header plus one row per year)
  void printReport(std::ostream &t_out, const std::string &t_title,
                   const std::vector<YearlyResult> &t_results) const;

  // picks the column widths so every value in the report lines up
  ReportLayout
  calculateReportLayout(const std::ostream &t_out,
                        const std::vector<YearlyResult> &t_results) const;

  // helper to print the top section of each report table
  void printReportHeader(std::ostream &t_out, const std::string &t_title,
                         const ReportLayout &t_layout) const;

  // helper to print one row of data in the table
  void printReportRow(std::ostream &t_out, const ReportLayout &t_layout,
                      int t_year, double t_balance, double t_interest) const;

  // figures out how much interest is earned in a single month
  double calculateMonthlyInterest(double t_balance, double t_deposit) const;
};

#endif // AIRGEAD_BANKING_INVESTMENT_H_
