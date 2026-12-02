#!/bin/bash
# Save a Scarab git checkout's source state (vs. 63fc7eb) as the patch behind a cached binary.
# usage: SCARAB_DIR=/path/to/scarab-git-checkout save_patch.sh <binary-name>   e.g. scarab_63fc7eb-dirty_3
set -e
out=$(cd "$(dirname "$0")/../../patches/scarab" && pwd)/$1.patch
cd "${SCARAB_DIR:?set SCARAB_DIR to the Scarab git checkout the binary was built from}"
{ git diff --ignore-submodules HEAD -- src
  for f in $(git ls-files --others --exclude-standard src); do git diff --no-index /dev/null "$f" || true; done
} > "$out"
grep -c "^diff --git" "$out"
