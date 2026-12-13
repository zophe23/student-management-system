#!/bin/sh
# End-to-end tests: feed menu choices into the program and check the output.
# Run with:  make test

BIN=./students
pass=0
fail=0

# $1 = test name, $2 = text that must appear, $3 = program input
expect() {
    if printf "$3" | $BIN | grep -qF -- "$2"; then
        echo "  ok    $1"
        pass=$((pass + 1))
    else
        echo "  FAIL  $1 (expected to see: $2)"
        fail=$((fail + 1))
    fi
}

# $1 = test name, $2 = text that must NOT appear, $3 = program input
reject() {
    if printf "$3" | $BIN | grep -qF -- "$2"; then
        echo "  FAIL  $1 (should not see: $2)"
        fail=$((fail + 1))
    else
        echo "  ok    $1"
        pass=$((pass + 1))
    fi
}

echo "Running tests..."

LOAD='7\ndata/students.csv\n'

expect "empty list"          "The list is empty."              '1\n0\n'
expect "load csv"            "Loaded 6 student(s)."            "${LOAD}0\ny\n"
expect "add student"         "Added Marie Collet."             '2\nCollet\nMarie\n123\n0\ny\n'
expect "reject duplicate"    "already a student with number"   "${LOAD}2\nX\nY\n2479912\n0\ny\n"
expect "search by number"    "Okafor"                          "${LOAD}4\n2479912\n0\ny\n"
expect "search miss"         "No student with number 1."       "${LOAD}4\n1\n0\ny\n"
expect "surname, any case"   "Tim"                             "${LOAD}5\nSCHNEIDER\n0\ny\n"
expect "delete student"      "Student 2475561 deleted."        "${LOAD}3\n2475561\n0\ny\n"
reject "deleted is gone"     "Fischer"                         "${LOAD}3\n2475561\n1\n0\ny\n"
expect "bad menu input"      "Please type a number from 0 to 8" 'abc\n0\n'
expect "bad number input"    "Please enter a positive whole number" '4\nxyz\n5\n0\n'
expect "comma in name"       "Names can't contain commas."     '2\nA,B\nA\nB\n1\n0\ny\n'
expect "missing file"        "Couldn't open"                   '7\nnope.csv\n0\n'
expect "unsaved warning"     "unsaved changes"                 '2\nA\nB\n1\n0\ny\n'

# Sorting: after option 6 the smallest number must come first
first=$(printf "${LOAD}6\n0\ny\n" | $BIN | grep -A4 "Sorted." | tail -1)
case "$first" in
    *2475561*) echo "  ok    sort order"; pass=$((pass + 1)) ;;
    *) echo "  FAIL  sort order (first row: $first)"; fail=$((fail + 1)) ;;
esac

# Saving and loading again gives back the same students
tmp=$(mktemp)
printf "${LOAD}8\n$tmp\n0\n" | $BIN > /dev/null
expect "save + reload"       "Loaded 6 student(s)."            "7\n$tmp\n0\ny\n"

# Broken lines in a CSV are skipped, not crashed on
printf 'Good,Line,1\nonly,two\nBad,Number,abc\nGood,Line,1\n' > "$tmp"
expect "skip bad csv lines"  "skipped 3 line(s)"               "7\n$tmp\n0\ny\n"
rm -f "$tmp"

echo
echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
