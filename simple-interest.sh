#!/usr/bin/env bash

# Calculate simple interest from principal, annual rate, and time in years.

read -r -p "Enter the principal amount: " principal
read -r -p "Enter the annual rate of interest (%): " rate
read -r -p "Enter the time period (years): " time

# Validate that inputs are non-empty numbers.
if [[ ! "$principal" =~ ^[0-9]+([.][0-9]+)?$ ||
      ! "$rate" =~ ^[0-9]+([.][0-9]+)?$ ||
      ! "$time" =~ ^[0-9]+([.][0-9]+)?$ ]]; then
  echo "Error: Please enter valid non-negative numbers for principal, rate, and time." >&2
  exit 1
fi

if ! interest=$(LC_ALL=C awk -v p="$principal" -v r="$rate" -v t="$time" '
  BEGIN {
    p += 0; r += 0; t += 0
    # Sort the factors so large × small balances the first multiplication.
    if (p > r) { swap = p; p = r; r = swap }
    if (r > t) { swap = r; r = t; t = swap }
    if (p > r) { swap = p; p = r; r = swap }
    printf "%.2f", ((t / 100) * p) * r
  }
'); then
  echo "Error: Could not calculate simple interest (awk failed)." >&2
  exit 1
fi
if [[ ! "$interest" =~ ^[0-9]+[.][0-9]{2}$ ]]; then
  echo "Error: The interest calculation exceeded the supported numeric range." >&2
  exit 1
fi
printf "Simple interest: %s\n" "$interest"
