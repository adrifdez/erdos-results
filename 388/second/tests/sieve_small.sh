#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
BIN=${BIN:-build/s388}
OUT=${OUT:-tests/out/sieve_small}
mkdir -p "$OUT"
export THREADS=${THREADS:-4}
status=0
for spec in "4 100000" "6 1000000" "8 1000000" "10 1000000" "12 1000000" "16 1000000" "20 1000000" "24 1000000" "28 1000000" "32 1000000" "52 1000000"; do
  set -- $spec
  k=$1; n=$2
  rm -rf "$OUT/x_k$k"
  $BIN sieve --k $k --xa 1 --xb $n --out "$OUT/x_k$k" --chunks 64 2> "$OUT/sieve_k$k.log"
  python3 tests/xagg.py "$OUT/x_k$k" "$OUT/survivors_k$k.txt" > "$OUT/agg_k$k.txt"
  build/direct "$OUT/x_k$k/plan.txt" $k 1 $n $THREADS "$OUT/direct_k$k.txt" > "$OUT/direct_k$k.out" 2>/dev/null
  python3 src/brute.py $k $n > "$OUT/brute_k$k.txt"
  python3 - "$OUT" $k $n <<'PY'
import sys
out, k, n = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
surv = [tuple(map(int, l.split())) for l in open(f"{out}/survivors_k{k}.txt")]
direct = sorted(int(l) for l in open(f"{out}/direct_k{k}.txt"))
brute = [int(l.split()[2]) for l in open(f"{out}/brute_k{k}.txt") if l.startswith("solution")]
brute_count = int(open(f"{out}/brute_k{k}.txt").readline().split()[5])
agg = {l.split()[0]: l.split()[1:] for l in open(f"{out}/agg_k{k}.txt")}
dout = {l.split()[0]: l.split()[1:] for l in open(f"{out}/direct_k{k}.out")}
sieve_x = [x for x, _ in surv]
sieve_sq = [x for x, f in surv if f]
ok_direct = sieve_x == direct and agg["stage2_survivors"] == dout["stage2_survivors"]
ok_brute = len(sieve_sq) == brute_count and sieve_sq[:50] == brute
extra = ""
if k == 4:
    extra = f" keeps_every_x {int(sieve_x == list(range(1, n + 1)))}"
if k == 6:
    extra = f" keeps_x2 {int(2 in sieve_x)} x2_square {int((2, 1) in surv)}"
verdict = "PASS" if ok_direct and ok_brute and (k != 4 or sieve_x == list(range(1, n + 1))) and (k != 6 or (2, 1) in surv) else "FAIL"
print(f"{verdict} k={k} N={n} sieve_survivors={len(sieve_x)} direct_survivors={len(direct)} "
      f"stage2_sieve={agg['stage2_survivors'][0]} stage2_direct={dout['stage2_survivors'][0]} "
      f"sieve_exact_squares={len(sieve_sq)} brute_solutions={brute_count} first_solutions={brute[:5]}{extra}")
PY
done | tee "$OUT/RESULTS.txt"
grep -q FAIL "$OUT/RESULTS.txt" && exit 1 || exit 0
