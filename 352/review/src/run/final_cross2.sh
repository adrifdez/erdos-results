#!/bin/bash
cd "${REF352_DIR:-.}"
claimed=($(cat claimed.txt))
out=logs/final_cross_summary.txt
for n in $(seq 20 36); do
  f=${claimed[$((n-1))]}
  r1=$(timeout 300 taskset -c 0-7 nice -n 10 ./exact352_final $n $((f+1)) 1 1 1 | tail -1)
  echo "N=$n claimed=$f method=1 | upper: $r1" >> $out
done
for n in $(seq 1 14); do
  t0=$(date +%s)
  r=$(timeout 300 taskset -c 0-7 nice -n 10 ./brute352 $n | cut -d" " -f1-3)
  echo "BRUTE N=$n claimed=${claimed[$((n-1))]} secs=$(( $(date +%s) - t0 )) $r" >> $out
done
echo DONE >> $out
