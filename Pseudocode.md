# Airgead Banking Investment Calculator - Pseudocode
## Author: Brendan
## Course: CS 210 - Programming Languages

---

## Main Program Logic

```
BEGIN Main Program

    LOOP (allow user to test multiple scenarios)

        CALL displayInputScreen()

        SET initialAmount    = CALL getPositiveDouble("Initial Investment Amount")
        SET monthlyDeposit   = CALL getPositiveDouble("Monthly Deposit")
        SET annualInterest   = CALL getPositiveDouble("Annual Interest")
        SET numberOfYears    = CALL getPositiveInt("Number of Years")

        DISPLAY confirmed input values to user
        CALL pauseScreen()

        CREATE Investment object with initialAmount, monthlyDeposit, annualInterest, numberOfYears

        CALL investment.displayWithoutMonthlyDeposits()
        CALL investment.displayWithMonthlyDeposits()

        PROMPT user "Would you like to test with different values? (y/n)"
        READ userChoice

    END LOOP when userChoice is not 'y' or 'Y'

    DISPLAY goodbye message

END Main Program
```

---

## Investment Class

### Data Members
```
m_initialAmount    : double  (starting investment)
m_monthlyDeposit   : double  (monthly contribution)
m_annualInterest   : double  (annual interest rate as percentage)
m_numberOfYears    : int     (duration of investment)
```

### calculateMonthlyInterest(balance, deposit)
```
    RETURN (balance + deposit) * ((annualInterest / 100) / 12)
```

### displayWithoutMonthlyDeposits()
```
    CALL printReportHeader("Without Additional Monthly Deposits")

    SET balance = initialAmount

    FOR year = 1 TO numberOfYears
        SET yearInterest = 0

        FOR month = 1 TO 12
            SET monthlyInterest = CALL calculateMonthlyInterest(balance, 0)
            ADD monthlyInterest TO yearInterest
            ADD monthlyInterest TO balance
        END FOR

        CALL printReportRow(year, balance, yearInterest)
    END FOR
```

### displayWithMonthlyDeposits()
```
    CALL printReportHeader("With Additional Monthly Deposits")

    SET balance = initialAmount

    FOR year = 1 TO numberOfYears
        SET yearInterest = 0

        FOR month = 1 TO 12
            SET monthlyInterest = CALL calculateMonthlyInterest(balance, monthlyDeposit)
            ADD monthlyInterest TO yearInterest
            ADD monthlyDeposit + monthlyInterest TO balance
        END FOR

        CALL printReportRow(year, balance, yearInterest)
    END FOR
```

---

## Input Validation Functions

### getPositiveDouble(prompt)
```
    LOOP
        DISPLAY prompt
        READ value
        IF value is not a number OR value < 0
            DISPLAY error message
            CLEAR input buffer
        ELSE
            RETURN value
        END IF
    END LOOP
```

### getPositiveInt(prompt)
```
    LOOP
        DISPLAY prompt
        READ value
        IF value is not an integer OR value <= 0
            DISPLAY error message
            CLEAR input buffer
        ELSE
            RETURN value
        END IF
    END LOOP
```

### pauseScreen()
```
    DISPLAY "Press Enter to continue..."
    WAIT for user to press Enter
```

---

## Compound Interest Formula Reference

```
Monthly Interest = (Opening Amount + Deposited Amount) * ((Annual Rate / 100) / 12)
Closing Balance  = Opening Amount + Deposited Amount + Monthly Interest
```
