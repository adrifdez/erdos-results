#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

THREADS="${THREADS:-20}"
FIRST="${FROM:-${FIRST:-100}}"
LAST="${TO:-${LAST:-126}}"

g++ -O3 -march=native -std=c++17 -o mu1200 mu1200.cpp -lgmp -lpthread

mkdir -p controls_out results
if [ "${SKIP_CONTROLS:-0}" != 1 ]; then
  python3 controls.py --threads "$THREADS" | tee controls_out/controls.log
fi

python3 driver.py --from "$FIRST" --to "$LAST" --out results/results.jsonl --state results/state --threads "$THREADS"
python3 check_witness.py results/results.jsonl
