#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
BIN=${BIN:-build/s388}
OUT=${OUT:-tests/out/lloop_reference}
P=${P:-tests/out/runge/params_k52.txt}
mkdir -p "$OUT"
export THREADS=${THREADS:-4}
LO=$(awk '$1=="Lo"{print $2}' $P)
check() {
  local name=$1 a=$2 b=$3 hi=$4 block=$5
  local d="$OUT/l_$name"
  rm -rf "$d"
  $BIN lloop --params $P --out "$d" --l-begin $a --l-end $b --block $block --hi $hi 2>/dev/null
  python3 tests/lagg.py "$d" > "$OUT/${name}_program.txt"
  python3 src/lref.py $P $a $b $LO $hi > "$OUT/${name}_python.txt"
  local steps
  steps=$(grep '^steps' "$OUT/${name}_program.txt")
  if diff <(grep -v '^steps' "$OUT/${name}_program.txt") "$OUT/${name}_python.txt" > /dev/null && echo "$steps" | grep -q 'fallbacks 0 '; then
    echo "PASS $name l=[$a,$b] $(grep -E '^(hits|sumX)' "$OUT/${name}_python.txt" | tr '\n' ' ') $steps"
  else
    echo "FAIL $name l=[$a,$b] $(grep -E '^(tested|sumX|hits)' "$OUT/${name}_program.txt" | tr '\n' ' ') $steps; reference: $(grep -E '^(tested|sumX|hits)' "$OUT/${name}_python.txt" | tr '\n' ' ')"
  fi
}
HI=$(awk '$1=="Hi"{print $2}' $P)
L=$(awk '$1=="L"{print $2}' $P)
WIDE24=$(python3 -c "print($LO + 10**24)")
WIDE30=$(python3 -c "print($LO + 10**30)")
{
check gmp_start 1 3000000 $HI 1000000
check around_lfast 266435456 270435456 $HI 1000000
check at_1e9 1000000000 1004000000 $HI 1000000
check at_5e10 50000000000 50004000000 $HI 1000000
check end $((L - 4000000)) $L $HI 1000000
check wide24_at_1e11 100000000000 100002000000 $WIDE24 700000
check wide24_end $((L - 2000000)) $L $WIDE24 700000
check wide30_start 1 300000 $WIDE30 100000
check wide30_lfast 267935456 268935456 $WIDE30 300000
} | tee "$OUT/RESULTS.txt"
grep -q FAIL "$OUT/RESULTS.txt" && exit 1 || exit 0
