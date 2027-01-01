#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
for d in tests/out/full/run_k32 tests/out/full/run_k36 tests/out/full/run_k40 tests/out/full/run_k44 tests/out/full/run_k48 tests/out/full/referee_k44 tests/out/full/referee_k48; do
  python3 src/summary.py --params $d/params.txt --proof-log $d/proof_log.txt --xdir $d/x --ldir $d/l --out $d/summary.txt > /dev/null
  echo "$d: $(grep -c 'Python recheck.*: 1' $d/summary.txt) recheck, $(tail -n 1 $d/summary.txt)"
done
R=tests/out/resume
if diff <(grep -v "CPU seconds" $R/run/summary.txt) <(grep -v "CPU seconds" tests/out/full/run_k48/summary.txt) > $R/diff.txt; then
  echo "PASS resumed summary equals the uninterrupted k=48 summary (CPU-time lines excluded): $(tail -n 1 $R/run/summary.txt)" | tee -a $R/RESULTS.txt
else
  echo "FAIL resumed summary differs" | tee -a $R/RESULTS.txt
fi
