#!/bin/bash
cd "${REF600_DIR:-.}"
mkdir -p logs/runs work
step() {
  name=$1; shift
  start=$(date +%s)
  summary=$(taskset -c 0-7 nice -n 10 python3 sat600.py "$@" --out logs/runs/$name.jsonl --workdir work | tail -1)
  echo "$(date -u +%FT%TZ) $name wall=$(( $(date +%s) - start ))s $summary" >> logs/pipeline.log
}
step n16_k3_m64_witnessH --n 16 --k 3 --m 64 --deltas 8 --graph6 'GsXP_['
step n11_k1_m21_sat --n 11 --k 1 --m 21 --stop-on-sat
step n11_k1_m22 --n 11 --k 1 --m 22
step n11_k2_m30_sat --n 11 --k 2 --m 30 --stop-on-sat
step n11_k2_m31 --n 11 --k 2 --m 31
step n11_k3_m36_sat --n 11 --k 3 --m 36 --stop-on-sat
step n11_k3_m37 --n 11 --k 3 --m 37
step n16_k3_m65 --n 16 --k 3 --m 65 --free-deltas 12,13,14,15
step n13_k2_m40 --n 13 --k 2 --m 40
step n14_k2_m45 --n 14 --k 2 --m 45
step n15_k2_m52 --n 15 --k 2 --m 52
step n16_k2_m58 --n 16 --k 2 --m 58
step n13_k3_m46 --n 13 --k 3 --m 46 --free-deltas 12
step n14_k3_m53 --n 14 --k 3 --m 53 --free-deltas 12,13
step n15_k3_m61 --n 15 --k 3 --m 61 --free-deltas 12,13,14
echo "$(date -u +%FT%TZ) PIPELINE DONE" >> logs/pipeline.log
