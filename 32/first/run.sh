#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

THREADS="${THREADS:-20}"
SPLIT="${SPLIT:-8}"
TARGET_N="${TARGET_N:-1272}"
TARGET_K="${TARGET_K:-16}"
CONTROL_KMAX="${CONTROL_KMAX:-15}"
MUST_SUCCEED="${MUST_SUCCEED:-1210,1270}"
SKIP_CONTROLS="${SKIP_CONTROLS:-0}"

mkdir -p out
g++ -O3 -march=native -std=c++17 -pthread -Wall -o cover32 cover32.cpp
echo "built cover32 ($(date -u +%FT%TZ)), THREADS=$THREADS SPLIT=$SPLIT"

if [ "$SKIP_CONTROLS" != 1 ] && [ ! -f out/controls.ok ]; then
  echo "running controls (log in out/controls.log)"
  if ! python3 controls.py --bin ./cover32 --threads "$THREADS" --kmax "$CONTROL_KMAX" \
      --split "$SPLIT" --must-succeed "$MUST_SUCCEED" > out/controls.log 2>&1; then
    tail -n 40 out/controls.log
    echo "controls failed: target not started"
    exit 1
  fi
  tail -n 25 out/controls.log
  touch out/controls.ok
fi

n="$TARGET_N"
while true; do
  log="out/target_${TARGET_K}_${n}.log"
  echo "target: k=$TARGET_K N=$n ($(date -u +%FT%TZ))"
  set +e
  ./cover32 "$n" "$TARGET_K" --threads "$THREADS" --split "$SPLIT" --stats \
    --done "out/target_${TARGET_K}_${n}.done" > "$log" 2>&1
  status=$?
  set -e
  cat "$log"
  if grep -q "^RESULT NONE" "$log"; then
    echo "no set of $TARGET_K shifts covers [2,$n]: M($TARGET_K) = $((n - 1)) if [2,$((n - 1))] is covered"
    break
  fi
  if grep -q "^RESULT FOUND" "$log"; then
    shifts="$(grep "^RESULT FOUND" "$log" | sed 's/.*shifts=//')"
    python3 check_witness.py "$n" "$shifts" "$TARGET_K"
    reach="$(python3 check_witness.py --largest "$shifts")"
    echo "cover found: $shifts reaches [2,$reach]; continuing at N=$((reach + 1))"
    n=$((reach + 1))
    continue
  fi
  echo "target run did not finish (exit $status); rerun run.sh to resume from out/target_${TARGET_K}_${n}.done"
  exit 1
done
