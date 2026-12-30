#!/usr/bin/env bash
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
THREADS="${THREADS:-8}"
OUT="${OUT:-$HERE/out}"
LOGS="${LOGS:-$HERE/logs}"
STAMP="$(date -u +%Y%m%dT%H%M%SZ)"
mkdir -p "$OUT" "$LOGS"

g++ -O2 -march=native -std=c++17 -pthread -Wall -Wextra -o "$HERE/sweep711" "$HERE/sweep711.cpp"
echo "built sweep711 (threads $THREADS)"

if [ "${SKIP_CONTROLS:-0}" != "1" ]; then
  python3 "$HERE/controls.py" --threads "$THREADS" --out "$OUT/controls" \
    ${CONTROL_GROUPS:+--groups "$CONTROL_GROUPS"} ${DERIVE_BIG:+--derive-big} \
    2>&1 | tee "$LOGS/controls_$STAMP.log"
fi

if [ "${ONLY_CONTROLS:-0}" != "1" ]; then
  python3 "$HERE/production.py" --threads "$THREADS" --out "$OUT/production" \
    2>&1 | tee "$LOGS/production_$STAMP.log"
fi
