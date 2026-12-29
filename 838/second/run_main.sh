#!/bin/bash
set -u
BIN=${BIN:-./search}
THREADS=${THREADS:-4}
OUT=${OUT:-main}
TS=${TS-taskset -c 0-7 nice -n 10}
mkdir -p "$OUT"
for T in "$@"; do
    $TS /usr/bin/time -v "$BIN" 15 "$T" "$THREADS" "$OUT/n15_t$T" >> "$OUT/n15_t$T.log" 2>> "$OUT/n15_t$T.time"
    echo "exit $?" >> "$OUT/n15_t$T.log"
done
