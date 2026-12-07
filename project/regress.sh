#!/bin/sh
# Compare every scenario trace and representative report windows with fixtures.
# Run from the project directory after building crossing.

passed=0
failed=0
actual=$(mktemp)
trap 'rm -f "$actual"' 0 1 2 15

for input in scenarios/*.txt; do
    name=$(basename "$input")
    expected="expected/$name"
    if [ ! -f "$expected" ]; then
        echo "FAIL  regression $name (missing $expected)"
        failed=$((failed + 1))
    elif ./crossing "$input" > "$actual" && diff -u "$expected" "$actual"; then
        echo "PASS  regression $name"
        passed=$((passed + 1))
    else
        echo "FAIL  regression $name"
        failed=$((failed + 1))
    fi
done

report_input="report_in/report.txt"
check_report() {
    name=$1
    expected=$2
    expected_status=$3
    start=$4
    end=$5

    ./crossing "$report_input" --report "$start" "$end" > "$actual"
    status=$?
    if [ "$status" -eq "$expected_status" ] && diff -u "$expected" "$actual"; then
        echo "PASS  regression $name"
        passed=$((passed + 1))
    else
        echo "FAIL  regression $name (exit $status, expected $expected_status)"
        failed=$((failed + 1))
    fi
}

if [ -f "$report_input" ]; then
    check_report report_normal report_out/report_normal 0 1791273600 1791273630
    check_report report_invalidTime report_out/report_invalidTime.txt 1 1791273601 1791273600
    check_report report_outofRange report_out/report_outofRange 1 0 100
else
    echo "FAIL  report regressions (missing $report_input)"
    failed=$((failed + 1))
fi

echo "Regression summary: $((passed + failed)) total, $passed passed, $failed failed"
test "$failed" -eq 0
