#!/usr/bin/env bash
# Run a lab4-opt sweep's batch descriptors one after another, then save sci's visualize
# output. sci skips completed sims, so re-running resumes where a sweep stopped.
#   INFRA_DIR: the scarab-infra checkout (default: this repo's scarab-infra/).
#   DOCKER_CONFIG: an empty config, so sci pulls the public image anonymously.
#   SCI_BUILDS_MAX_AGE_DAYS=0: never prune cached binaries.
# usage: run_sweep.sh <experiment>
set -u
exp=$1
here=$(cd "$(dirname "$0")/.." && pwd)
cd "${INFRA_DIR:-$here/../scarab-infra}"
export DOCKER_CONFIG=$here/dockercfg
export SCI_BUILDS_MAX_AGE_DAYS=0
res=$here/results
mkdir -p "$res"
for d in json/${exp}_b*.json; do
  b=$(basename "$d" .json)
  echo "=== $b start $(date '+%F %T')  avail_mem=$(free -m | awk '/^Mem:/{print $7}')MB"
  ./sci --sim "$b"; rc=$?
  echo "=== $b end $(date '+%F %T') rc=$rc"
done
./sci --visualize "$exp" > "$res/${exp}_visualize.txt" 2>&1
echo "=== all batches done $(date '+%F %T'); visualize -> $res/${exp}_visualize.txt"
