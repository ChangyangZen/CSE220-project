#!/usr/bin/env bash
# Run lab4_final2 in 5 sequential batches (~12 sims each) so concurrent sims stay well
# below the host's memory (sci's local runner otherwise starts int(0.9*nproc) = 21 at once).
# Completed sims are skipped by sci, so re-running this resumes where it stopped.
# INFRA_DIR: the scarab-infra checkout (default: this repo's scarab-infra/).
set -u
cd "${INFRA_DIR:-$(dirname "$0")/../../scarab-infra}"
for i in 1 2 3 4 5; do
  echo "=== batch $i start $(date '+%F %T')  avail_mem=$(free -m | awk '/^Mem:/{print $7}')MB"
  ./sci --sim lab4_final2_b$i; rc=$?
  echo "=== batch $i end $(date '+%F %T') rc=$rc"
done
echo "=== all batches done $(date '+%F %T')"
