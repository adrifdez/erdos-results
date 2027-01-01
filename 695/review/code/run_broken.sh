#!/bin/bash
set -u
export OMP_NUM_THREADS=${OMP_NUM_THREADS:-8}
for b in 1 2 3 4 5 6; do
  T0=$(date +%s)
  ./run_cases.sh ./chains_b$b > cases_b$b.log 2>&1
  ./run_published.sh ./chains_b$b 20 > published_b$b.log 2>&1
  OUT=$(nice -n 19 taskset -c 0-7 ./chains_b$b 21 65000000000000 8 2>&1 | grep -E '^COUNTS|FATAL')
  echo "H21 b$b $OUT" > h21_b$b.log
  T1=$(date +%s)
  echo "variant b$b done in $((T1 - T0)) s"
done
