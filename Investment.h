// ============================================================================
// Investment.h
// Author: Brendan
// Course: CS 210 - Programming Languages
// Description: Header for the Investment class, sets up everything I need
//              to calculate compound interest and show the reports.
// ============================================================================

#ifndef AIRGEAD_BANKING_INVESTMENT_H_
#define AIRGEAD_BANKING_INVESTMENT_H_

#include <string>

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

  // these two do the main work - they calculate and print each report
  void displayWithoutMonthlyDeposits() const;
  void displayWithMonthlyDeposits() const;

private:
  double m_initialAmount;  // how much they start with
  double m_monthlyDeposit; // how much they put in each month
  double m_annualInterest; // yearly interest rate as a percent
  int m_numberOfYears;     // how many years to run the calculation

  // helper to print the top section of each report table
  void printReportHeader(const std::string &t_title) const;

  // helper to print one row of data in the table
  void printReportRow(int t_year, double t_balance, double t_interest) const;

  // figures out how much interest is earned in a single month
  double calculateMonthlyInterest(double t_balance, double t_deposit) const;
};

#endif // AIRGEAD_BANKING_INVESTMENT_H_
