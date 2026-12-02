#!/usr/bin/env bash
# Steps 1-4 on the dev set: lab4opt_a (fixes + corrected control), then b (leads),
# c (TMP/IPCP coordination), d (parameter families). 442 sims, roughly 4 h at ~12 at a time.
set -u
cd "$(dirname "$0")/.."
mkdir -p logs
for x in a b c d; do
  tools/run_sweep.sh lab4opt_$x > logs/sim_lab4opt_$x.log 2>&1
done
