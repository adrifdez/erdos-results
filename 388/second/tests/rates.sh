#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export THREADS=${THREADS:-4}
R=tests/out/rates
rm -rf $R; mkdir -p $R
P=tests/out/runge/params_k52.txt
{
echo "machine: $(lscpu | grep 'Model name' | sed 's/ \+/ /g'), threads $THREADS pinned to 4 cores, nice 19"
s0=$(date +%s.%N)
build/s388 sieve --k 52 --xa 1 --xb 1000000000000000 --out $R/x --chunk-begin 0 --chunk-end 12 2>/dev/null
build/s388 sieve --k 52 --xa 1 --xb 1000000000000000 --out $R/x --chunk-begin 1012 --chunk-end 1024 2>/dev/null
s1=$(date +%s.%N)
python3 - $R/x <<'PY'
import glob, sys
secs = [float(l.split()[1]) for f in glob.glob(sys.argv[1] + "/chunk_*.txt") for l in open(f) if l.startswith("seconds")]
cands = [int(l.split()[1]) for f in glob.glob(sys.argv[1] + "/chunk_*.txt") for l in open(f) if l.startswith("class_candidates")]
print(f"sieve: {len(secs)} chunks of 1024, mean {sum(secs)/len(secs):.2f} s per chunk per thread, "
      f"{sum(secs)/sum(cands)*1e9:.3f} ns per class candidate, whole sieve {1024*sum(secs)/len(secs)/3600:.2f} CPU-h")
PY
echo "sieve wall time for 24 chunks on $THREADS threads: $(python3 -c "print(round($s1 - $s0, 1))") s"
i=0
for b in 0 1 100 101 200 201 300 301 415 416; do
  THREADS=1 build/s388 lloop --params $P --out $R/l --block-begin $b --block-end $((b + 1)) 2>/dev/null &
  i=$((i + 1))
  if [ $((i % 4)) -eq 0 ]; then wait; fi
done
wait
python3 - $R/l $P <<'PY'
import sys
ldir, params = sys.argv[1], sys.argv[2]
L = int([l.split()[1] for l in open(params) if l.startswith("L ")][0])
rows = []
for b in (0, 1, 100, 101, 200, 201, 300, 301, 415, 416):
    d = {}
    for line in open(f"{ldir}/block_{b:06d}.txt"):
        p = line.split()
        if p[0] in ("tested", "seconds"):
            d[p[0]] = float(p[1])
        if p[0] == "gmp_steps":
            d["gmp"] = int(p[1])
    rows.append((b, d))
    print(f"l block {b}: {int(d['tested'])} values, {d['gmp']} GMP steps, {d['seconds']:.2f} s, {d['seconds']/d['tested']*1e9:.2f} ns per l")
fast = [d for b, d in rows if b != 0]
ns = sum(d["seconds"] for d in fast) / sum(d["tested"] for d in fast)
b0 = rows[0][1]["seconds"]
total = b0 + (L - rows[0][1]["tested"]) * ns
print(f"l loop: fast blocks {ns*1e9:.2f} ns per l; block 0 {b0:.1f} s; whole l loop {total/3600:.2f} CPU-h")
PY
} | tee $R/RESULTS.txt
