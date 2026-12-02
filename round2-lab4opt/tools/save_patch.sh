#!/bin/bash
# Save a Scarab git checkout's source state (vs. 63fc7eb) as the patch behind a cached binary,
# plus the binary's hash.
# usage: SCARAB_DIR=/path/to/scarab-git-checkout save_patch.sh <binary-name>   e.g. scarab_63fc7eb-dirty_13
#   INFRA_DIR: the scarab-infra checkout holding scarab_builds/ (default: this repo's scarab-infra/).
set -e
here=$(cd "$(dirname "$0")/../.." && pwd)
out=$here/patches/scarab/$1.patch
infra=${INFRA_DIR:-$here/scarab-infra}
cd "${SCARAB_DIR:?set SCARAB_DIR to the Scarab git checkout the binary was built from}"
{ git diff --ignore-submodules HEAD -- src
  for f in $(git ls-files --others --exclude-standard src); do git diff --no-index /dev/null "$f" || true; done
} > "$out"
sha256sum "$infra/scarab_builds/$1.opt" | sed "s#  .*#  $1.opt#" > "$here/patches/scarab/$1.sha256"
grep -c "^diff --git" "$out"
