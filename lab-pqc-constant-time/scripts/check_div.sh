#!/bin/sh
# Static check on the compiled kernels: the constant-time object must contain no
# division instruction, and the naive one must (else it demonstrates nothing).
# Usage: check_div.sh compress_ct.o compress_naive.o
set -eu

if [ "$(uname -m)" != "x86_64" ]; then
    echo "skip check_div: only implemented for x86_64"
    exit 0
fi

count_div() {
    listing=$(objdump -d --no-show-raw-insn "$1")
    printf '%s\n' "$listing" | grep -cE '[[:space:]]i?div[bwlq]?[[:space:]]' || true
}

ct=$(count_div "$1")
naive=$(count_div "$2")
echo "div instructions: compress_ct=$ct compress_naive=$naive"

if [ "$ct" -ne 0 ]; then
    echo "FAIL: constant-time kernel contains a division" >&2
    exit 1
fi
if [ "$naive" -eq 0 ]; then
    echo "FAIL: naive kernel was optimised into a division-free form" >&2
    exit 1
fi
echo "ok check_div"
