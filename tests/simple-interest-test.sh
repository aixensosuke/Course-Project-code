#!/usr/bin/env bash
# Run with: bash tests/simple-interest-test.sh
set -eu
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT

check_result() {
  local input=$1 expected=$2 result
  result=$(printf '%s' "$input" | bash "$root/simple-interest.sh")
  if [[ "$result" != "Simple interest: $expected" ]]; then
    printf 'Expected interest %s, got: %s\n' "$expected" "$result" >&2
    exit 1
  fi
}

check_result $'1000\n5\n2\n' 100.00
check_result $'123.45\n2.5\n1.5\n' 4.63
check_result $'1000\n0\n2\n' 0.00

if printf '1000\n-5\n2\n' | bash "$root/simple-interest.sh" >"$tmp/out" 2>"$tmp/err"; then
  echo 'Negative rate was accepted' >&2
  exit 1
fi
[[ ! -s "$tmp/out" ]]
grep -q 'valid non-negative numbers' "$tmp/err"

# Substitute only awk, so the Bash entry point and input validation still run.
printf '#!/bin/sh\nexit 7\n' >"$tmp/awk"
chmod +x "$tmp/awk"
if printf '1000\n5\n2\n' | PATH="$tmp:$PATH" bash "$root/simple-interest.sh" >"$tmp/out" 2>"$tmp/err"; then
  echo 'Calculator reported success despite awk failure' >&2
  exit 1
fi
[[ ! -s "$tmp/out" ]]
grep -Fq 'awk failed' "$tmp/err"
echo '5 calculator checks passed.'
