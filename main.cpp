// ============================================================================
// main.cpp
// Author: Brendan
// Course: CS 210 - Programming Languages
// Description: Driver file for the Airgead Banking investment app. Gets the
//              users input and shows them two reports - one without monthly
//              deposits and one with. They can re-run it with new values.
// ============================================================================

#include "Investment.h"
#include <iomanip>
#include <iostream>
#include <limits>    // for numeric_limits used in input validation
#include <stdexcept> // for runtime_error exceptions
#include <string>

using namespace std;

// function prototypes
void displayInputScreen();
void displayConfirmation(double t_initialAmount, double t_monthlyDeposit,
                         double t_annualInterest, int t_numberOfYears);
double getPositiveDouble(const string &t_prompt);
int getPositiveInt(const string &t_prompt);
void pauseScreen();
void runApplication();

// keeping main minimal like the Airgead standards say to do
// just calls the app function and catches any weird errors
int main() {
  try {
    runApplication();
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
  char userChoice;

  do {
    displayInputScreen(); // show the header

    // get all four inputs from the user (each one validates itself)
    double initialAmount = getPositiveDouble("Initial Investment Amount: $");
    double monthlyDeposit = getPositiveDouble("Monthly Deposit: $");
    double annualInterest = getPositiveDouble("Annual Interest (%): ");
    int numberOfYears = getPositiveInt("Number of Years: ");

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
    cin >> userChoice;
    cin.ignore(numeric_limits<streamsize>::max(), '\n'); // clear leftover input

  } while (userChoice == 'y' || userChoice == 'Y');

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

// asks for a positive double and keeps asking until they give a valid one
// uses try/catch like Airgead standards want instead of just if statements
double getPositiveDouble(const string &t_prompt) {
  double value;

  while (true) {
    try {
      cout << t_prompt;
      cin >> value;

      // if they typed something thats not a number
      if (cin.fail()) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        throw runtime_error("Input was not a valid number.");
      }

      // cant have negative money
      if (value < 0) {
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        throw runtime_error("Value cannot be negative.");
      }

      cin.ignore(numeric_limits<streamsize>::max(), '\n');
      return value;
    } catch (const runtime_error &t_error) {
      cout << "  Error: " << t_error.what() << " Please try again." << endl;
    }
  }
}

// same idea as getPositiveDouble but for integers
// needs to be greater than zero since you cant invest for 0 years
int getPositiveInt(const string &t_prompt) {
  int value;

  while (true) {
    try {
      cout << t_prompt;
      cin >> value;

      if (cin.fail()) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        throw runtime_error("Input was not a valid integer.");
      }

      // years has to be at least 1
      if (value <= 0) {
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        throw runtime_error("Value must be greater than zero.");
      }

      cin.ignore(numeric_limits<streamsize>::max(), '\n');
      return value;
    } catch (const runtime_error &t_error) {
      cout << "  Error: " << t_error.what() << " Please try again." << endl;
    }
  }
}

// just waits for them to press enter
void pauseScreen() {
  cout << endl << "Press Enter to continue..." << endl;
  cin.get();
}
