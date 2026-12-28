#!/bin/sh
# Runs every script in tests/cases and compares its output with the .out file.
# Set RUNNER to run the program through another tool, such as valgrind.
cd "$(dirname "$0")/.." || exit 1
failed=0
total=0
for input in tests/cases/*.in; do
	total=$((total + 1))
	# shellcheck disable=SC2086
	if ! $RUNNER ./lsystem-studio "$input" > build/actual.out ||
	   ! diff -u "${input%.in}.out" build/actual.out; then
		echo "FAIL $input"
		failed=$((failed + 1))
	fi
done
echo "script tests: $((total - failed)) of $total passed"
[ "$failed" -eq 0 ]
