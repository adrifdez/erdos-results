#!/bin/bash
cd "${REF352_DIR:-.}"
out=logs/final_local_summary.txt
: > $out
for n in $(seq 27 66); do
  t0=$(date +%s)
  timeout 30 taskset -c 0-7 nice -n 10 ./local352 witnesses.txt $n 1000000 $n 12 > logs/final_local_N$n.log
  echo "N=$n secs=$(( $(date +%s) - t0 )) improvements=$(grep -c IMPROVED logs/final_local_N$n.log) $(grep FINAL logs/final_local_N$n.log)" >> $out
done
echo DONE >> $out
