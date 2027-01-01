#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
K=${K:-52}
X1=${X1:-1000000000000000}
OUT=${OUTDIR:-out}
export THREADS=${THREADS:-8}
mkdir -p build "$OUT"
find "$OUT" -name '*.tmp.*' -delete
echo "start $(date -u +%FT%TZ) k=$K x1=$X1 threads=$THREADS out=$OUT"
g++ -O3 -march=native -std=c++17 -Wall -Wextra -o build/s388 src/s388.cpp -lgmp -lpthread
if [ -f "$OUT/params.txt" ]; then
  grep -qx "k $K" "$OUT/params.txt" && grep -qx "x1 $X1" "$OUT/params.txt" || {
    echo "$OUT/params.txt belongs to another k or x1"
    exit 1
  }
fi
if ! grep -qx "proof_ok 1" "$OUT/params.txt" 2>/dev/null; then
  rm -f "$OUT/params.tmp" "$OUT/proof.tmp"
  echo "runge($K, $X1, \"$OUT/params.tmp\", \"$OUT/proof.tmp\")" | gp -q -f src/runge.gp > /dev/null 2>&1
  mv "$OUT/proof.tmp" "$OUT/proof_log.txt"
  mv "$OUT/params.tmp" "$OUT/params.txt"
fi
grep -qx "proof_ok 1" "$OUT/params.txt" || {
  echo "Runge data or enclosure proof failed, see $OUT/proof_log.txt"
  exit 1
}
echo "enclosure proved $(date -u +%FT%TZ)"
build/s388 sieve --k "$K" --xa 1 --xb "$X1" --out "$OUT/x" 2> "$OUT/sieve.log"
echo "sieve done $(date -u +%FT%TZ)"
build/s388 lloop --params "$OUT/params.txt" --out "$OUT/l" 2> "$OUT/lloop.log"
echo "l loop done $(date -u +%FT%TZ)"
python3 src/summary.py --params "$OUT/params.txt" --proof-log "$OUT/proof_log.txt" --xdir "$OUT/x" --ldir "$OUT/l" \
  --out "$OUT/summary.txt" > /dev/null
tail -n 1 "$OUT/summary.txt"
echo "end $(date -u +%FT%TZ)"
