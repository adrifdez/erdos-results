#!/bin/bash
cd "${REF600_DIR:-.}"
start=$(date +%s)
for r in 0 1 2 3 4 5 6 7; do
  (taskset -c 0-7 nice -n 10 nauty-geng -q -d2 11 $r/8 | taskset -c 0-7 nice -n 10 ./bf 4 > logs/bf_n11_d2_part$r.log) &
done
wait
echo "wall $(( $(date +%s) - start )) s" > logs/bf_n11_done.log
