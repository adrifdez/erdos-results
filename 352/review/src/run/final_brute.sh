#!/bin/bash
cd "${REF352_DIR:-.}"
claimed=($(cat claimed.txt))
out=logs/final_brute_summary.txt
: > $out
for n in $(seq 15 30); do
  t0=$(date +%s)
  r=$(timeout 300 taskset -c 0-7 nice -n 10 ./brute352 $n)
  rc=$?
  echo "BRUTE N=$n claimed=${claimed[$((n-1))]} rc=$rc secs=$(( $(date +%s) - t0 )) $(echo "$r" | cut -d" " -f1-3)" >> $out
  if [ $rc -ne 0 ]; then break; fi
done
echo DONE >> $out
