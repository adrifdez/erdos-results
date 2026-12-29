#!/bin/bash
cd "${REF352_DIR:-.}"
claimed=($(cat claimed.txt))
out=logs/final_exists_summary.txt
: > $out
for n in $(seq 2 66); do
  f=${claimed[$((n-1))]}
  t0=$(date +%s)
  timeout 120 taskset -c 0-7 nice -n 10 ./exact352_final $n $f 1 1 0 100 0 4611686018427387904 1 > logs/final_exists_N$n.log
  rc=$?
  t1=$(date +%s)
  echo "N=$n claimed=$f rc=$rc secs=$((t1-t0)) $(grep -c "^SET size=$f valid=1" logs/final_exists_N$n.log) $(grep RESULT logs/final_exists_N$n.log)" >> $out
done
echo DONE >> $out
