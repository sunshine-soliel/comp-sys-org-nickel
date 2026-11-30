#!/bin/sh
# run_tests.sh: runs every unit test, then every scenario test, and ends with
# one line: how many tests passed and how many failed.
#
# Usage (make test does this for you):
#   sh tests/run_tests.sh MICROWAVE UNIT_TEST...
#
# Unit tests print one PASS or FAIL line per check. A test program that
# crashes or that a sanitizer stops counts as one more FAIL.
#
# Scenario tests: for every scenarios/NAME.txt there is either
#   scenarios/NAME.trace   expected output of   MICROWAVE scenarios/NAME.txt
#   scenarios/NAME.report  expected output of   MICROWAVE scenarios/NAME.txt --report
# A scenario passes if the output matches the file exactly.

microwave=$1
shift
results=$(mktemp)

# 1. Unit tests
for t in "$@"; do
    out=$(mktemp)
    if ! "./$t" > "$out" 2>&1; then
        echo "FAIL: $t crashed or a sanitizer stopped it (see above)" >> "$out"
    fi
    cat "$out"
    cat "$out" >> "$results"
    rm -f "$out"
done

# 2. Scenario tests
for input in scenarios/*.txt; do
    [ -e "$input" ] || continue          # no scenarios yet
    name=${input%.txt}
    if [ -e "$name.trace" ]; then
        expected="$name.trace"
        mode=""
    elif [ -e "$name.report" ]; then
        expected="$name.report"
        mode="--report"
    else
        echo "FAIL: scenario $input has no .trace or .report file" | tee -a "$results"
        continue
    fi
    # 2>&1: a sanitizer report goes to stderr, so it makes the diff fail too
    if "./$microwave" "$input" $mode 2>&1 | diff - "$expected" > /dev/null; then
        echo "PASS: scenario $input" | tee -a "$results"
    else
        echo "FAIL: scenario $input (run: diff <(./$microwave $input $mode) $expected)" | tee -a "$results"
    fi
done

passed=$(grep -c '^PASS' "$results")
failed=$(grep -c '^FAIL' "$results")
rm -f "$results"

echo "$passed passed, $failed failed"
[ "$failed" -eq 0 ]
