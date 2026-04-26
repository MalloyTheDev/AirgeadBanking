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
#include <iostream>
#include <string>

using namespace std;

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

// prints the header section at the top of each report
void Investment::printReportHeader(const string &t_title) const {
  cout << endl;
  cout << setfill('=') << setw(66) << "=" << endl;
  cout << setfill(' ');

  // figure out the padding so the title is centered
  int padding = (66 - static_cast<int>(t_title.length())) / 2;
  cout << setw(padding + static_cast<int>(t_title.length())) << t_title << endl;

  cout << setfill('=') << setw(66) << "=" << endl;
  cout << setfill(' ');

  // column labels
  cout << right << setw(8) << "Year" << setw(24) << "Year End Balance"
       << setw(30) << "Year End Earned Interest" << endl;

  // line under headers
  cout << setfill('-') << setw(66) << "-" << endl;
  cout << setfill(' ');
}

// prints one row of data (year number, balance, interest)
void Investment::printReportRow(int t_year, double t_balance,
                                double t_interest) const {
  cout << right << setw(8) << t_year << setw(15) << "$ " << fixed
       << setprecision(2) << left << setw(12) << t_balance << right << setw(13)
       << "$ " << fixed << setprecision(2) << left << setw(12) << t_interest
       << endl;
}

// report for growth WITHOUT any extra monthly deposits
// only the initial amount earns interest here
void Investment::displayWithoutMonthlyDeposits() const {
  printReportHeader("Balance and Interest Without Additional Monthly Deposits");

  double balance = m_initialAmount; // start with what they invested

  for (int year = 1; year <= m_numberOfYears; ++year) {
    double yearInterest = 0.0; // tracks total interest for this year

    // go through each month and add interest
    for (int month = 1; month <= 12; ++month) {
      double monthlyInterest =
          calculateMonthlyInterest(balance, 0.0); // no deposit
      yearInterest += monthlyInterest;
      balance += monthlyInterest; // balance grows each month
    }

    printReportRow(year, balance, yearInterest);
  }
}

// report for growth WITH the monthly deposits included
// each month adds the deposit and interest to the balance
void Investment::displayWithMonthlyDeposits() const {
  cout << fixed << setprecision(2);
  string title = "Balance and Interest With Additional Monthly Deposits";
  printReportHeader(title);

  double balance = m_initialAmount; // start with initial investment

  for (int year = 1; year <= m_numberOfYears; ++year) {
    double yearInterest = 0.0; // tracks total interest for this year

    for (int month = 1; month <= 12; ++month) {
      // interest is based on balance + that months deposit
      double monthlyInterest =
          calculateMonthlyInterest(balance, m_monthlyDeposit);
      yearInterest += monthlyInterest;
      balance += m_monthlyDeposit + monthlyInterest; // add deposit and interest
    }

    printReportRow(year, balance, yearInterest);
  }
}
