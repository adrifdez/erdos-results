#!/usr/bin/env bash
cd "$(dirname "$0")/.."
for t in 1 2; do
  /usr/bin/time -f "%e %U %S" -o measure/time_100_t$t.txt taskset -c 0-7 nice -n 10 ./mu1200 solve 100 --threads $t > measure/solve_100_t$t.json
done
for n in 101 107 112 113 120 126; do
  /usr/bin/time -f "%e %U %S" -o measure/time_${n}_t2.txt taskset -c 0-7 nice -n 10 ./mu1200 solve $n --threads 2 > measure/solve_${n}_t2.json
done
echo done > measure/finished
