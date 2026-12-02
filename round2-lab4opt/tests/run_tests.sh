#!/usr/bin/env bash
# Build and run the lab4-opt prefetcher unit tests (host gcc, no simulator needed).
set -e
cd "$(dirname "$0")"
SRC=${SCARAB_SRC:-../../scarab/src}
OUT=${TMPDIR:-/tmp}/lab4opt_tests
mkdir -p "$OUT"
gcc -std=gnu11 -O1 -g -Wall -Wno-unused-function -Wno-unused-variable -I"$SRC" \
    test_prefetchers.c stubs.c params.c -o "$OUT/test_prefetchers"
"$OUT/test_prefetchers" "$@"
