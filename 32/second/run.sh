#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
THREADS="${THREADS:-8}"
TARGET_N="${TARGET_N:-1272}"
TARGET_K="${TARGET_K:-16}"
LOWER_WITNESS="${LOWER_WITNESS:-0,1,5,7,8,14,16,17,21,25,45,60,144,206,208,279}"
mkdir -p state
g++ -O3 -march=native -std=c++17 -Wall -o split32 src/split32.cpp
python3 check_witness.py "$((TARGET_N - 1))" "$LOWER_WITNESS" --k "$TARGET_K" | tee -a target.log
if [ "${SKIP_CONTROLS:-0}" != "1" ]; then
    python3 controls.py --threads "$THREADS" --state state/controls 2>&1 | tee controls.log
fi
python3 driver.py target --N "$TARGET_N" --k "$TARGET_K" --threads "$THREADS" --state "state/target_${TARGET_N}_${TARGET_K}" --lower-witness "$LOWER_WITNESS" 2>&1 | tee -a target.log
