#!/usr/bin/env bash
# End-to-end checks for the nqueens command-line program.
# Usage: tests/cli_test.sh <directory containing nqueens>
set -u

BIN_DIR=${1:-.}
EXE=""
if [ -e "$BIN_DIR/nqueens.exe" ]; then EXE=".exe"; fi

pass=0
fail=0

ok()  { pass=$((pass + 1)); echo "[ PASS ] $1"; }
bad() { fail=$((fail + 1)); echo "[ FAIL ] $1"; [ -n "${2:-}" ] && echo "$2" | sed 's/^/         /'; }

# expect_exit <description> <expected code> <command...>
expect_exit() {
    local desc=$1 expected=$2
    shift 2
    local output
    output=$("$@" 2>&1)
    local code=$?
    if [ "$code" -eq "$expected" ]; then
        ok "$desc"
    else
        bad "$desc (exit $code, expected $expected)" "$output"
    fi
}

# Verifies that the last N-row board printed by a program is a valid solution.
# expect_solution <description> <n> <command...>
expect_solution() {
    local desc=$1 n=$2
    shift 2
    local output
    output=$("$@" 2>&1)
    local code=$?
    if [ "$code" -ne 0 ]; then
        bad "$desc (exit $code)" "$output"
        return
    fi
    local verdict
    verdict=$(printf '%s\n' "$output" | awk -v n="$n" '
        /^\|/ { rows[++count] = $0 }
        END {
            if (count < n) { print "no board printed"; exit }
            start = count - n
            for (r = 1; r <= n; r++) {
                line = rows[start + r]
                col = (index(line, "Q") - 2) / 2
                if (col < 0) { print "row " r " has no queen"; exit }
                cols[r] = col
            }
            for (a = 1; a <= n; a++) for (b = a + 1; b <= n; b++) {
                d = cols[a] - cols[b]; if (d < 0) d = -d
                if (d == 0 || d == b - a) { print "rows " a " and " b " attack"; exit }
            }
            print "ok"
        }')
    if [ "$verdict" = "ok" ]; then
        ok "$desc"
    else
        bad "$desc: $verdict" "$output"
    fi
}

NQ="$BIN_DIR/nqueens$EXE"

# Top-level usage
expect_exit     "no arguments shows usage"        1  "$NQ"
expect_exit     "--help"                          0  "$NQ" --help
expect_exit     "method --help"                   0  "$NQ" genetic --help
expect_exit     "unknown method"                  1  "$NQ" annealing 8

# backtrack
expect_solution "backtrack default (8)"           8  "$NQ" backtrack
expect_solution "backtrack 1 queen"               1  "$NQ" backtrack 1
expect_solution "backtrack 12"                    12 "$NQ" backtrack 12
expect_exit     "backtrack 3 has no solution"     2  "$NQ" backtrack 3
expect_exit     "backtrack rejects non-number"    1  "$NQ" backtrack abc
expect_exit     "backtrack rejects 0"             1  "$NQ" backtrack 0
expect_exit     "backtrack rejects extra args"    1  "$NQ" backtrack 8 9
expect_exit     "backtrack rejects --seed"        1  "$NQ" backtrack 8 --seed 1

# genetic
expect_solution "genetic default (8)"             8  "$NQ" genetic --seed 1
expect_solution "genetic with all parameters"     6  "$NQ" genetic 6 --seed 2 --population 600 --survival 0.1 --mutation 0.2
expect_solution "genetic options before N"        10 "$NQ" genetic --mutation=0.1 10 --seed=3
expect_exit     "genetic gives up at limit"       3  "$NQ" genetic 200 --seed 1 --population 4 --max-generations 2
expect_exit     "genetic 2 has no solution"       2  "$NQ" genetic 2
expect_exit     "genetic rejects survival 0"      1  "$NQ" genetic 8 --survival 0
expect_exit     "genetic rejects survival 1"      1  "$NQ" genetic 8 --survival 1
expect_exit     "genetic rejects mutation 2"      1  "$NQ" genetic 8 --mutation 2
expect_exit     "genetic rejects population 1"    1  "$NQ" genetic 8 --population 1
expect_exit     "genetic rejects bad seed"        1  "$NQ" genetic --seed x
expect_exit     "genetic rejects repeated option" 1  "$NQ" genetic --seed 1 --seed 2

# minconflicts
expect_solution "minconflicts default (8)"        8  "$NQ" minconflicts --seed 3
expect_solution "minconflicts 20"                 20 "$NQ" minconflicts --seed=4 20
expect_exit     "minconflicts 100000"             0  "$NQ" minconflicts 100000
expect_exit     "minconflicts gives up at limit"  3  "$NQ" minconflicts 5000 --seed 1 --max-steps 0
expect_exit     "minconflicts 3 has no solution"  2  "$NQ" minconflicts 3
expect_exit     "minconflicts unknown option"     1  "$NQ" minconflicts --fast
expect_exit     "minconflicts rejects --population" 1 "$NQ" minconflicts --population 10

# construct
expect_solution "construct default (8)"           8  "$NQ" construct
expect_solution "construct 14 (n % 6 == 2)"       14 "$NQ" construct 14
expect_solution "construct 15 (n % 6 == 3)"       15 "$NQ" construct 15
expect_exit     "construct 1000000"               0  "$NQ" construct 1000000
expect_exit     "construct 3 has no solution"     2  "$NQ" construct 3
expect_exit     "construct rejects non-number"    1  "$NQ" construct 1e3

# all
expect_exit     "all 12"                          0  "$NQ" all 12 --seed 5
expect_exit     "all 3 has no solution"           2  "$NQ" all 3
expect_exit     "all rejects --population"        1  "$NQ" all 8 --population 10
output=$("$NQ" all 12 --seed 5 2>&1)
if [ "$(printf '%s\n' "$output" | grep -c ' solved ')" -eq 4 ]; then
    ok "all 12 solves with every method"
else
    bad "all 12 solves with every method" "$output"
fi
output=$("$NQ" all 5000 --seed 5 2>&1)
if printf '%s\n' "$output" | grep -q '^backtrack *skipped' &&
   printf '%s\n' "$output" | grep -q '^genetic *skipped' &&
   [ "$(printf '%s\n' "$output" | grep -c ' solved ')" -eq 2 ]; then
    ok "all 5000 skips the slow methods"
else
    bad "all 5000 skips the slow methods" "$output"
fi

# Same seed, same board.
if [ "$("$NQ" minconflicts --seed 9 15 | grep '^|')" = "$("$NQ" minconflicts --seed 9 15 | grep '^|')" ]; then
    ok "minconflicts is reproducible with --seed"
else
    bad "minconflicts is reproducible with --seed"
fi

echo
echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
