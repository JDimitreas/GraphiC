#!/bin/sh
# Golden-file tests for the lexer.
#
# For every tests/lexer/NAME.gc:
#   NAME.out  expected stdout (required)
#   NAME.err  expected stderr (optional; if present the program must exit 1,
#             otherwise stderr must be empty and the exit code 0)
#
# Usage: tests/run_tests.sh path/to/graphic

BIN=${1:-build/graphic}
DIR=$(dirname "$0")/lexer
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

pass=0
fail=0

for src in "$DIR"/*.gc; do
    name=$(basename "$src" .gc)
    exp_out="$DIR/$name.out"
    exp_err="$DIR/$name.err"
    rm -f "$TMP"/diff_*

    "$BIN" --tokens "$src" >"$TMP/out" 2>"$TMP/err"
    code=$?

    ok=1
    if ! diff -u "$exp_out" "$TMP/out" >"$TMP/diff_out"; then ok=0; fi

    if [ -f "$exp_err" ]; then
        # Error messages contain the file path; compare with it normalised.
        sed "s|$src|$name.gc|g" "$TMP/err" >"$TMP/err_norm"
        if ! diff -u "$exp_err" "$TMP/err_norm" >"$TMP/diff_err"; then ok=0; fi
        [ "$code" -eq 1 ] || ok=0
    else
        [ -s "$TMP/err" ] && ok=0
        [ "$code" -eq 0 ] || ok=0
    fi

    if [ "$ok" -eq 1 ]; then
        pass=$((pass + 1))
        echo "PASS $name"
    else
        fail=$((fail + 1))
        echo "FAIL $name (exit code $code)"
        cat "$TMP/diff_out" 2>/dev/null
        cat "$TMP/diff_err" 2>/dev/null
        [ -f "$exp_err" ] || cat "$TMP/err"
    fi
done

echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
