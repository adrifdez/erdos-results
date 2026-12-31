#!/bin/bash
cd "$HOME/ref461"
for pair in "$@"; do
  t=${pair%:*}
  b=${pair#*:}
  start=$(date +%s.%N)
  taskset -c 0-7 ./search461 "$t" "$b" > "claim3_${t}_${b}.out" 2> "claim3_${t}_${b}.err"
  status=$?
  end=$(date +%s.%N)
  echo "pair t=$t b=$b exit=$status seconds=$(echo "$end - $start" | bc) $(head -1 claim3_${t}_${b}.out)" >> claim3_progress.log
done
echo "stream done $*" >> claim3_progress.log
