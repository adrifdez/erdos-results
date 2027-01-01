#!/usr/bin/env bash
set -euo pipefail
shopt -s nullglob
cd "$(dirname "$0")"
export JOBS="${JOBS:-8}"
export TIME_LIMIT="${TIME_LIMIT:-0}"
export SEARCH_OPTIONS="${SEARCH_OPTIONS:---prefix 13}"
export OUT_DIR="${OUT_DIR:-out}"
mkdir -p "$OUT_DIR"
if [ ! -x cover ] || [ cover.cpp -nt cover ]; then
    g++ -O2 -march=native -std=c++17 -o cover cover.cpp
fi
{
    echo "started $(date -u +%Y-%m-%dT%H:%M:%SZ) jobs=$JOBS options=$SEARCH_OPTIONS time_limit=$TIME_LIMIT"
    sha256sum cover.cpp driver.py candidates.txt verify.py
} >> "$OUT_DIR/run.log"
nice -n 19 python3 -u driver.py candidates.txt 2>&1 | tee -a "$OUT_DIR/run.log"
results=("$OUT_DIR"/*_full.txt "$OUT_DIR"/*_minus_*.txt)
verify_status=0
if [ ${#results[@]} -gt 0 ]; then
    python3 verify.py "${results[@]}" > "$OUT_DIR/verify.log" || verify_status=$?
    tail -n 1 "$OUT_DIR/verify.log" | tee -a "$OUT_DIR/run.log"
fi
echo "finished $(date -u +%Y-%m-%dT%H:%M:%SZ) verify_status=$verify_status" >> "$OUT_DIR/run.log"
exit "$verify_status"
