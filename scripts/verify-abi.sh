#!/bin/sh
set -eu

if [ "$#" -ne 2 ]; then
    echo "Usage: $0 <sdk-include-kernel.mk> <expected-kernel-package-version>" >&2
    exit 2
fi

kernel_mk="$1"
expected="$2"

[ -f "$kernel_mk" ] || {
    echo "ERROR: SDK include/kernel.mk not found" >&2
    exit 2
}

actual="$(sed -n 's/^[[:space:]]*LINUX_VERMAGIC[[:space:]]*[:?+]*=[[:space:]]*//p' "$kernel_mk" | head -n 1 | tr -d '[:space:]')"

[ -n "$actual" ] || {
    echo "ERROR: LINUX_VERMAGIC is missing" >&2
    exit 1
}

expected_hash="$(printf '%s\n' "$expected" | sed -n 's/.*~\([0-9a-fA-F]*\)-r[0-9][0-9]*$/\1/p')"

[ -n "$expected_hash" ] || {
    echo "ERROR: Cannot parse expected ABI" >&2
    exit 2
}

echo "SDK ABI:    $actual"
echo "Device ABI: $expected_hash"

if [ "$actual" != "$expected_hash" ]; then
    echo "ABI MISMATCH — refusing to build."
    exit 1
fi

echo "ABI MATCH"
