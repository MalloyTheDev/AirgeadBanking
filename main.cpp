// ============================================================================
// main.cpp
// Author: Brendan
// Course: CS 210 - Programming Languages
// Description: Driver file for the Airgead Banking investment app. Gets the
//              users input and shows them two reports - one without monthly
//              deposits and one with. They can re-run it with new values.
// ============================================================================

#include "InputParsing.h"
#include "Investment.h"
#include <exception>
#include <iomanip>
#include <iostream>
#include <stdexcept> // for runtime_error exceptions
#include <string>

using namespace std;

// thrown when there is nothing left to read (Ctrl+D, Ctrl+Z or a closed pipe)
// this does NOT derive from runtime_error on purpose, so the prompt loops
// below dont catch it and keep asking forever
class InputClosedError : public exception {
public:
  const char *what() const noexcept override {
    return "No more input is available.";
  }
};

// function prototypes
void displayInputScreen();
void displayConfirmation(double t_initialAmount, double t_monthlyDeposit,
                         double t_annualInterest, int t_numberOfYears);
string readInputLine();
double getNonNegativeDouble(const string &t_prompt, double t_maxValue);
int getPositiveInt(const string &t_prompt, int t_maxValue);
void pauseScreen();
void runApplication();

// keeping main minimal like the Airgead standards say to do
// just calls the app function and catches any weird errors
int main() {
  try {
    runApplication();
  } catch (const InputClosedError &) {
    // input ran out, so there is nothing more to do but stop normally
    cout << "\nNo more input. Exiting." << endl;
    return 0;
  } catch (const exception &t_error) {
    // if something unexpected breaks, let the user know and exit cleanly
    cerr << "A fatal error occurred: " << t_error.what() << endl;
    cerr << "The program will now exit." << endl;
    return 1;
  }

  return 0;
}

// this is where the actual program loop runs
void runApplication() {
  bool runAgain = false;

  do {
    displayInputScreen(); // show the header

    // get all four inputs from the user (each one validates itself)
    double initialAmount = getNonNegativeDouble("Initial Investment Amount: $",
                                                kMaxCurrencyAmount);
    double monthlyDeposit =
        getNonNegativeDouble("Monthly Deposit: $", kMaxCurrencyAmount);
    double annualInterest = getNonNegativeDouble("Annual Interest (%): ",
                                                 kMaxAnnualInterestPercent);
    int numberOfYears = getPositiveInt("Number of Years: ", kMaxYears);

    // show them what they typed in so they can double check
    displayConfirmation(initialAmount, monthlyDeposit, annualInterest,
                        numberOfYears);

    pauseScreen(); // wait for them to hit enter before showing reports

    // create the Investment object with their values
    Investment investment(initialAmount, monthlyDeposit, annualInterest,
                          numberOfYears);

    // show both reports
    investment.displayWithoutMonthlyDeposits();
    cout << endl;
    investment.displayWithMonthlyDeposits();

    // see if they want to go again with different numbers
    cout << endl;
    cout << "Would you like to test with different values? (y/n): ";
    runAgain = isYesResponse(readInputLine());

  } while (runAgain);

  cout << endl;
  cout << "Thank you for using the Airgead Banking Investment Calculator!"
       << endl;
  cout << "Goodbye." << endl;
}

// prints the app header with the stars border
void displayInputScreen() {
  cout << endl;
  cout << setfill('*') << setw(40) << "*" << endl;
  cout << setfill(' ');
  cout << "**   Airgead Banking Investment App  **" << endl;
  cout << setfill('*') << setw(40) << "*" << endl;
  cout << setfill(' ');
}

// shows the user a summary of what they entered
void displayConfirmation(double t_initialAmount, double t_monthlyDeposit,
                         double t_annualInterest, int t_numberOfYears) {
  cout << endl;
  cout << setfill('*') << setw(40) << "*" << endl;
  cout << setfill(' ');
  cout << "**       Data Input Confirmed        **" << endl;
  cout << setfill('*') << setw(40) << "*" << endl;
  cout << setfill(' ');
  cout << fixed << setprecision(2);
  cout << "  Initial Investment Amount: $" << t_initialAmount << endl;
  cout << "  Monthly Deposit:           $" << t_monthlyDeposit << endl;
  cout << "  Annual Interest:            " << t_annualInterest << "%" << endl;
  cout << "  Number of Years:            " << t_numberOfYears << endl;
  cout << setfill('*') << setw(40) << "*" << endl;
  cout << setfill(' ');
}

// reads one whole line of input
// throws InputClosedError if there is nothing left to read, since retrying
// at that point would just loop forever
string readInputLine() {
  string line;
  if (!getline(cin, line)) {
    throw InputClosedError();
  }
  return line;
}

// asks for a number that is zero or more and keeps asking until they give a
// valid one, uses try/catch like Airgead standards want
double getNonNegativeDouble(const string &t_prompt, double t_maxValue) {
  while (true) {
    try {
      cout << t_prompt;
      return parseNonNegativeDouble(readInputLine(), t_maxValue);
    } catch (const runtime_error &t_error) {
      cout << "  Error: " << t_error.what() << " Please try again." << endl;
    }
  }
}

// same idea as getNonNegativeDouble but for whole numbers
// needs to be greater than zero since you cant invest for 0 years
int getPositiveInt(const string &t_prompt, int t_maxValue) {
  while (true) {
    try {
      cout << t_prompt;
      return parsePositiveInt(readInputLine(), t_maxValue);
    } catch (const runtime_error &t_error) {
      cout << "  Error: " << t_error.what() << " Please try again." << endl;
    }
  }
}

// just waits for them to press enter
void pauseScreen() {
  cout << endl << "Press Enter to continue..." << endl;
  readInputLine(); // whatever they typed on this line is ignored
}
