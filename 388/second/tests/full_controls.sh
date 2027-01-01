#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export THREADS=${THREADS:-4}
mkdir -p tests/out/full
for spec in "32 1000000000" "36 20000000000" "40 400000000000" "44 500000000000" "48 18000000000000"; do
  set -- $spec
  K=$1 X1=$2 OUTDIR=$PWD/tests/out/full/run_k$1 job/run.sh > tests/out/full/run_k$1.log 2>&1
  tail -n 2 tests/out/full/run_k$1.log
done
