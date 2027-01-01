#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
BIN=${BIN:-build/s388}
OUT=${OUT:-tests/out/sieve_direct}
mkdir -p "$OUT"
export THREADS=${THREADS:-4}
compare() {
  local name=$1 dir=$2 k=$3 xa=$4 xb=$5 mode=$6
  shift 6
  python3 tests/xagg.py "$dir" "$OUT/${name}_sieve_list.txt" $mode > "$OUT/${name}_sieve.txt"
  build/direct "$dir/plan.txt" $k $xa $xb $THREADS "$OUT/${name}_direct_list.txt" "$@" > "$OUT/${name}_direct.txt" 2>/dev/null
  python3 - "$OUT" "$name" <<'PY'
import sys
out, name = sys.argv[1], sys.argv[2]
sieve = {l.split()[0]: l.split()[1:] for l in open(f"{out}/{name}_sieve.txt")}
direct = {l.split()[0]: l.split()[1:] for l in open(f"{out}/{name}_direct.txt")}
slist = [int(l.split()[0]) for l in open(f"{out}/{name}_sieve_list.txt")]
dlist = sorted(int(l) for l in open(f"{out}/{name}_direct_list.txt"))
same = sieve["stage2_survivors"] == direct["stage2_survivors"] and slist == dlist
print(f"{'PASS' if same else 'FAIL'} {name}: W {' '.join(sieve['W'])} "
      f"class_candidates {sieve['class_candidates'][0]} stage2 sieve {' '.join(sieve['stage2_survivors'])} "
      f"direct {' '.join(direct['stage2_survivors'])} final sieve {len(slist)} direct {len(dlist)}")
PY
}
{
if [ "${SKIP_SMALL:-0}" = 0 ]; then
for nw in 0 1 2; do
  d="$OUT/x_w$nw"; rm -rf "$d"
  $BIN sieve --k 52 --xa 1 --xb 200000000 --nwheel $nw --n3 4 --out "$d" --chunks 64 2>/dev/null
  compare "wheel$nw" "$d" 52 1 200000000 full
done
d="$OUT/x_w3"; rm -rf "$d"
$BIN sieve --k 52 --xa 1 --xb 200000000 --nwheel 3 --min-class-length 64 --n3 4 --out "$d" --chunks 64 2>/dev/null
compare "wheel3" "$d" 52 1 200000000 full
fi
NRES=1989487500
for n3 in 60 8; do
  for first in 0 7000000 994743750 1989487460; do
    last=$((first + 40))
    d="$OUT/x_prod_n3_${n3}_$first"; rm -rf "$d"
    $BIN sieve --k 52 --xa 1 --xb 1000000000000000 --n3 $n3 --index-begin $first --index-end $last --list-residues --out "$d" 2>/dev/null
    grep -h "^residue " "$d"/chunk_*.txt | awk '{print $2}' > "$OUT/classes_${n3}_$first.txt"
    W=$(awk '$1=="W"{print $2}' "$d/plan.txt")
    compare "production_n3_${n3}_indices_${first}_${last}" "$d" 52 1 1000000000000000 partial "$OUT/classes_${n3}_$first.txt" $W
  done
done
d="$OUT/x_prod_top"; rm -rf "$d"
$BIN sieve --k 52 --xa 999999700000001 --xb 1000000000000000 --n3 8 --out "$d" 2>/dev/null
compare "production_top_range_n3_8" "$d" 52 999999700000001 1000000000000000 full
} | tee -a "$OUT/RESULTS.txt"
grep -q FAIL "$OUT/RESULTS.txt" && exit 1 || exit 0
