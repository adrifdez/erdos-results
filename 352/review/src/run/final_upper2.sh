#!/bin/bash
cd "${REF352_DIR:-.}"
claimed=($(cat claimed.txt))
start=$(date +%s)
out=logs/final_upper_summary.txt
for n in $(seq 58 66); do
  f=${claimed[$((n-1))]}
  elapsed=$(( $(date +%s) - start ))
  remaining=$(( 1800 - elapsed ))
  if [ $remaining -lt 60 ]; then echo "BUDGET_STOP before N=$n" >> $out; break; fi
  t0=$(date +%s)
  timeout $remaining taskset -c 0-7 nice -n 10 ./exact352_final $n $((f+1)) 4 1 0 100 > logs/final_upper_N$n.log
  rc=$?
  echo "N=$n claimed=$f rc=$rc secs=$(( $(date +%s) - t0 )) threads=4 $(grep RESULT logs/final_upper_N$n.log)" >> $out
  if [ $rc -ne 0 ]; then echo "TIMEOUT_STOP at N=$n" >> $out; break; fi
done
echo DONE >> $out
