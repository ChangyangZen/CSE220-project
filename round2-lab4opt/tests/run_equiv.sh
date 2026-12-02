#!/usr/bin/env bash
# Replay one access stream through the dirty_11 prefetchers (a tree with
# patches/scarab/scarab_63fc7eb-dirty_11.patch applied) and through lab4-opt's (this repo's scarab/).
# With default parameters both must print the same request hash.
# usage: run_equiv.sh [accesses]   LAB4_PARAMS="NAME=v,..." applies to the lab4-opt run only.
set -e
cd "$(dirname "$0")"
NEW=${SCARAB_SRC:-$(cd ../../scarab/src && pwd)}
OLD=${OLD_SRC:?set OLD_SRC to src/ of a Scarab 63fc7eb tree with patches/scarab/scarab_63fc7eb-dirty_11.patch applied}
OUT=${TMPDIR:-/tmp}/lab4opt_equiv
mkdir -p "$OUT"
CF="-std=gnu11 -O2 -w"
gcc $CF -I"$NEW" -c stubs.c -o "$OUT/stubs.o"
gcc $CF -I"$NEW" -c params.c -o "$OUT/params.o"
gcc $CF -I"$OLD" equiv_replay.c "$OUT/stubs.o" "$OUT/params.o" -o "$OUT/replay_old"
gcc $CF -I"$NEW" equiv_replay.c "$OUT/stubs.o" "$OUT/params.o" -o "$OUT/replay_new"
echo "dirty_11 : $(LAB4_PARAMS= "$OUT/replay_old" "${1:-2000000}")"
echo "lab4-opt : $("$OUT/replay_new" "${1:-2000000}")   [${LAB4_PARAMS:-defaults}]"
