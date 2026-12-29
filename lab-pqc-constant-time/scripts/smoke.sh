#!/bin/sh
# CLI contract of the two binaries. Checks behaviour, never timing values.
# Usage: smoke.sh path/to/dudect path/to/bench
set -eu

fail() {
    echo "FAIL smoke: $1" >&2
    exit 1
}

expect_usage_error() {
    status=0
    "$@" >/dev/null 2>&1 || status=$?
    [ "$status" -eq 2 ] || fail "'$*' exited $status, expected 2"
}

out=$("$1" --samples 2000)
for target in compress_naive compress_softdiv compress_ct leaky_memcmp ct_memcmp; do
    printf '%s\n' "$out" | grep -q "^$target " || fail "dudect did not report $target"
done
[ "$("$1" --samples 2000 ct_memcmp | grep -c '^compress_')" -eq 0 ] || fail "target filter ignored"
expect_usage_error "$1" --samples 0
expect_usage_error "$1" --samples -5
expect_usage_error "$1" --samples 10x
expect_usage_error "$1" --samples
expect_usage_error "$1" no_such_target

out=$("$2" --iterations 5)
for op in keygen encaps decaps; do
    for threads in 1 2 4; do
        printf '%s\n' "$out" | grep -qE "^$op +$threads " || fail "bench lacks $op x$threads"
    done
done
expect_usage_error "$2" --iterations 0
expect_usage_error "$2" --iterations abc
expect_usage_error "$2" --bogus

echo "ok smoke"
