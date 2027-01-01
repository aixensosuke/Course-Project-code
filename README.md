# Simple Interest Calculator

## Project Overview

The Simple Interest Calculator is a beginner-friendly project that calculates the simple interest earned or paid on a principal amount over a specified period at a given annual rate of interest.

## Formula

**Simple Interest = (Principal × Rate × Time) / 100**

Where:
- **Principal** is the initial amount of money.
- **Rate** is the annual rate of interest, expressed as a percentage.
- **Time** is the duration in years.

## Example

If the principal is 1,000, the annual interest rate is 5%, and the time period is 2 years:

Simple Interest = (1,000 × 5 × 2) / 100 = 100

The simple interest is **100**, and the total amount is **1,100**.

## How to Use

From the repository root, run `bash simple-interest.sh` with Bash and awk installed. Enter the principal, annual rate (for example, `5` for 5%), and time in years, one value per prompt. Use non-negative numbers with a dot for decimals; leave out commas and currency symbols.

To run the same example without prompts:

```sh
printf '1000\n5\n2\n' | bash simple-interest.sh
```

```text
Simple interest: 100.00
```

The script prints the interest, not the total balance, rounded to two decimal places.

This project is intended for learning basic calculations and introductory scripting concepts.

## Run the smoke tests

From the repository root, run `bash tests/smoke.sh` (requires Bash and awk). The suite checks normal and decimal inputs, zero interest, and rejected input.

## World clock and timer (C)

Compile with `cc -std=c11 -Wall -Wextra courseproject.c -o clock`, then run `./clock`. Option 3 accepts a UTC time (hours 0–23) or a timer duration (hours 0–99); minutes and seconds must each be 0–59. Press Ctrl+C in the live world clock, stopwatch, or timer to return to the main menu without restarting the program. When a timer expires or is cancelled, its result remains visible above the menu until the next selection. Run `python3 tests/clock-smoke.py` for the clock and timer regression tests.
