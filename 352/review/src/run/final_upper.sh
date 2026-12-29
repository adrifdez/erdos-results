#!/bin/bash
cd "${REF352_DIR:-.}"
claimed=($(cat claimed.txt))
start=$(date +%s)
out=logs/final_upper_summary.txt
: > $out
for n in $(seq 1 66); do
  f=${claimed[$((n-1))]}
  elapsed=$(( $(date +%s) - start ))
  if [ $elapsed -gt 2400 ]; then echo "BUDGET_STOP before N=$n elapsed=$elapsed" >> $out; break; fi
  remaining=$(( 2400 - elapsed ))
  limit=$(( remaining < 1200 ? remaining : 1200 ))
  t0=$(date +%s)
  timeout $limit taskset -c 0-7 nice -n 10 ./exact352_final $n $((f+1)) 3 1 0 100 > logs/final_upper_N$n.log
  rc=$?
  t1=$(date +%s)
  echo "N=$n claimed=$f rc=$rc secs=$((t1-t0)) $(grep RESULT logs/final_upper_N$n.log)" >> $out
  if [ $rc -ne 0 ]; then echo "TIMEOUT_STOP at N=$n" >> $out; break; fi
done
echo DONE >> $out
