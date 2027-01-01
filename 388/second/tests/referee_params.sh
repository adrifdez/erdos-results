#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export THREADS=${THREADS:-4}
mkdir -p tests/out/full
for spec in "44 450000000000" "48 9000000000000"; do
  set -- $spec
  K=$1 X1=$2 OUTDIR=$PWD/tests/out/full/referee_k$1 job/run.sh > tests/out/full/referee_k$1.log 2>&1
  tail -n 2 tests/out/full/referee_k$1.log
done
