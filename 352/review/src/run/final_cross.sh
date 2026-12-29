#!/bin/bash
cd "${REF352_DIR:-.}"
claimed=($(cat claimed.txt))
out=logs/final_cross_summary.txt
: > $out
for n in $(seq 1 30); do
  f=${claimed[$((n-1))]}
  for m in 1 2; do
    r1=$(timeout 300 taskset -c 0-7 nice -n 10 ./exact352_final $n $((f+1)) 1 1 $m 100000 | tail -1)
    r2=$(timeout 300 taskset -c 0-7 nice -n 10 ./exact352_final $n $f 1 1 $m 100000 0 4611686018427387904 1 | grep -E "^SET|^RESULT" | awk "{print \$1, \$2, \$3, \$4}" | tr "\n" " ")
    echo "N=$n claimed=$f method=$m | upper: $r1 | exists: $r2" >> $out
  done
done
for n in $(seq 1 14); do
  t0=$(date +%s)
  r=$(timeout 300 taskset -c 0-7 nice -n 10 ./brute352 $n | cut -d" " -f1-3)
  echo "BRUTE N=$n claimed=${claimed[$((n-1))]} rc=$? secs=$(( $(date +%s) - t0 )) $r" >> $out
done
echo DONE >> $out
