#!/usr/bin/env bash
set -euo pipefail

calculator=${1:-$(dirname -- "${BASH_SOURCE[0]}")/../simple-interest.sh}

check() {
  local label=$1 input=$2 expected_status=$3 expected_output=$4 output status=0
  output=$(printf '%s' "$input" | bash -- "$calculator" 2>&1) || status=$?
  if [[ $status != "$expected_status" || $output != "$expected_output" ]]; then
    printf 'FAIL %s: expected exit %s and %q; got exit %s and %q\n' \
      "$label" "$expected_status" "$expected_output" "$status" "$output" >&2
    exit 1
  fi
  printf 'PASS %s\n' "$label"
}

invalid='Error: Please enter valid non-negative numbers for principal, rate, and time.'
check example $'1000\n5\n2\n' 0 'Simple interest: 100.00'
check fractional $'1234.50\n7.25\n1.5\n' 0 'Simple interest: 134.25'
check zero_rate $'1000\n0\n2\n' 0 'Simple interest: 0.00'
check negative $'-1000\n5\n2\n' 1 "$invalid"
check malformed $'1000\nnot-a-rate\n2\n' 1 "$invalid"
check missing_input $'1000\n5\n' 1 "$invalid"

# Simulate a failed calculator dependency without changing the caller's PATH.
(
  awk() { return 2; }
  export -f awk
  check awk_failure $'1000\n5\n2\n' 1 'Error: Could not calculate simple interest (awk failed).'
)
