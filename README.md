# Airgead Banking Investment Calculator

**Author:** Brendan
**Course:** CS 210 - Programming Languages
**Language:** C++

---

## Project Overview

This project is a console-based investment calculator built for a fictional company called Airgead Banking. The problem it solves is helping users see how their money could grow over time using compound interest. The user enters an initial investment, a monthly deposit, an annual interest rate, and the number of years they want to invest. The program then prints two reports, one showing how the balance grows from interest alone, and another showing how it grows when monthly deposits are added on top. It shows users the real impact of consistent contributions over time.

The application is structured around an `Investment` class that holds the financial values and handles the compound interest math, while `main.cpp` acts as the driver and handles user input/output and validation.

## Files in This Repository

* `main.cpp` is the driver file with the user interaction loop and input validation.
* `Investment.h` is the header file declaring the `Investment` class.
* `Investment.cpp` contains the compound interest logic and report formatting.
* `InputParsing.h` and `InputParsing.cpp` turn a typed line into a number and reject anything that is not a clean value in range.
* `Pseudocode.md` is the pseudocode design document I wrote before implementation.
* `CMakeLists.txt` is the CMake build for the app and the tests.
* `tests/` holds the unit tests (`unit_tests.cpp` with a small `test_framework.h`), plus golden tests in `tests/golden/` that pipe a saved input file into the app and compare the output line for line (`run_golden.cmake` runs them).
* `.github/workflows/ci.yml` is the GitHub Actions workflow that builds and tests on Linux, macOS and Windows, runs the sanitizers, and checks formatting with clang-format and clang-tidy.

## How to Build and Run

The quickest way is plain g++ with all three source files:

```bash
g++ -std=c++17 main.cpp Investment.cpp InputParsing.cpp -o airgead
./airgead
```

To build with CMake (3.16 or newer) and run the tests:

```bash
cmake -S . -B build
cmake --build build
cd build
ctest --output-on-failure
./airgead
```

On Windows with Visual Studio the build is multi-config, so add `--config Release` to the build command and `-C Release` to the ctest command. The executable ends up in `build/Release/` there.

Input limits:

* Initial investment and monthly deposit can be from 0 up to 1,000,000,000.
* Annual interest can be from 0 up to 100 percent.
* Number of years has to be a whole number from 1 to 100.

Anything outside those ranges, or anything with extra characters after the number (like `12abc` or `12.5` for years), gets an error and the prompt asks again. If the input ends (Ctrl+D, or a piped file runs out) the program prints `No more input. Exiting.` and quits.

---

## Reflection

### Summarize the project and what problem it was solving.

The Airgead Banking Investment Calculator is a C++ console application that lets a user model long-term investment growth. It solves a real problem since a lot of people have a hard time picturing how compound interest and steady contributions add up over years. By printing year-by-year reports both with and without monthly deposits, the program makes the difference visible. The user can run the calculation, change their inputs, and see right away how a small monthly contribution changes the outcome.

### What did you do particularly well?

I think the cleanest part of this project is the separation between the driver and the `Investment` class. `main.cpp` only handles input and output (the header, the input prompts, validation, and the loop), while `Investment.cpp` is responsible for the math and the report formatting. That separation made the code easier to read and easier to test as I built it. I also went beyond the minimum on input validation by using try/catch with `runtime_error` instead of just if statements, which matches the Airgead coding standards from the course. The user cant crash the program with bad input. Non-numeric entries, negatives, and zero years are all caught and reported with a clear message before the prompt repeats.

### Where could you enhance your code? How would these improvements make your code more efficient, secure, and so on?

There is room to improve in a few places. The biggest one is that the `Investment` class currently mixes calculation with output. The `displayWithMonthlyDeposits()` and `displayWithoutMonthlyDeposits()` methods both compute and print at the same time. Splitting those into a `calculate()` method that returns a vector of yearly results, plus a separate `display()` method, would make the class much more reusable. You could then write the same data to a file, a GUI, or a unit test without changing the math. From a security and robustness angle, I should also guard against extreme inputs since very large numbers could overflow a `double` over enough years, so input clamping with reasonable maxes would harden the program. Adding unit tests would catch any regressions if I refactored later.

### Which pieces of the code did you find most challenging to write, and how did you overcome this? What tools or resources are you adding to your support network?

The trickiest part for me was getting the formatted output to line up correctly. C++'s `iomanip` manipulators (`setw`, `setfill`, `setprecision`, and the `left`/`right` flags) interact with each other in ways that arent obvious. A `setw` only applies to the next thing printed, and `setfill` is sticky until you change it. I worked through this by reading the cppreference.com documentation carefully and by testing one row of output at a time until the columns lined up. The other challenge was input validation. Mixing `cin >> value` with `cin.getline` and `cin.get` requires careful buffer management, and I had to learn to consistently call `cin.ignore(numeric_limits<streamsize>::max(), '\n')` after every numeric read so leftover newlines wouldnt break the next prompt. Resources Im keeping in my support network: cppreference.com for the standard library, Stack Overflow for specific edge cases, and the C++ Core Guidelines for style and design questions.

### What skills from this project will be particularly transferable to other projects or course work?

Several skills from this project carry over directly. Object-oriented design (encapsulation, separating headers from implementation, getters and setters, and using `const` correctness on accessors) is foundational and applies to nearly every language Ill use going forward. Defensive input validation with structured exception handling is another transferable habit, since user input is always untrustworthy regardless of language. Writing pseudocode before implementation forced me to think through the logic before I wrote a single line of C++, which prevented a lot of mid-project rework. Finally, keeping clear, descriptive comments and consistent naming conventions (the `t_` prefix for parameters, `m_` for member variables) is a discipline that will make any future codebase easier to maintain.

### How did you make this program maintainable, readable, and adaptable?

Maintainability came from keeping responsibilities separated. The `Investment` class doesnt know anything about user input, and `main.cpp` doesnt know anything about the compound interest formula. If the formula changes, only one method needs editing. If the I/O changes (say to a GUI) the math stays untouched. Readability came from naming things plainly, breaking long methods into small helpers like `printReportHeader`, `printReportRow`, and `calculateMonthlyInterest`, and writing comments that explain the why rather than restating the what. Adaptability came from parameterizing every value the user might want to change. Nothing is hardcoded. The initial amount, deposit, rate, and term are all driven by user input, and the loop in `main.cpp` lets the user re-run with new values without restarting the program. The `Investment` class also exposes setters for each field, so any future code that wants to mutate an existing investment object can do so without rebuilding it from scratch.
