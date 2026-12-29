#!/bin/bash
cd "${REF600_DIR:-.}"
while pgrep -f "sat600.py --n 16 --k 3 --m 65 --free-deltas" > /dev/null; do sleep 20; done
echo "$(date -u +%FT%TZ) main step finished" >> logs/pipeline.log
step() {
  name=$1; shift
  start=$(date +%s)
  summary=$(taskset -c 0-7 nice -n 10 python3 sat600_v3.py "$@" --out logs/runs/$name.jsonl --workdir work | tail -1)
  echo "$(date -u +%FT%TZ) $name wall=$(( $(date +%s) - start ))s $summary" >> logs/pipeline.log
}
step n13_k2_m40 --n 13 --k 2 --m 40
step n14_k2_m45 --n 14 --k 2 --m 45
step n13_k3_m46 --n 13 --k 3 --m 46 --free-deltas 12
step n15_k2_m52 --n 15 --k 2 --m 52
step n14_k3_m53 --n 14 --k 3 --m 53 --free-deltas 12,13
step n16_k2_m58 --n 16 --k 2 --m 58
step n15_k3_m61 --n 15 --k 3 --m 61 --free-deltas 12,13,14
echo "$(date -u +%FT%TZ) PIPELINE2 DONE" >> logs/pipeline.log
