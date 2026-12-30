#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

THREADS="${THREADS:-8}"
FROM="${FROM:-101}"
TO="${TO:-126}"
RECORDS="${RECORDS:-results/records.jsonl}"
CHAIN="${CHAIN:-0}"
SKIP_CONTROLS="${SKIP_CONTROLS:-0}"

g++ -O3 -march=native -std=c++17 -Wall -Wextra -o mu1200 mu1200.cpp -lgmp -lpthread

mkdir -p results controls_out
if [ "$SKIP_CONTROLS" != "1" ]; then
    python3 controls.py --binary ./mu1200 --threads "$THREADS" --out controls_out
fi

chain_flag=()
if [ "$CHAIN" = "1" ]; then
    chain_flag=(--chain)
fi

python3 run.py --from "$FROM" --to "$TO" --threads "$THREADS" --records "$RECORDS" \
    --seed controls_out/records_2_100.jsonl ${chain_flag[@]+"${chain_flag[@]}"}

python3 check_witness.py "$RECORDS"
