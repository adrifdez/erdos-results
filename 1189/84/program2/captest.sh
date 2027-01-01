#!/bin/bash
set -u
cd "$(dirname "$0")"
g++ -O3 -march=native -std=c++17 -o cover cover.cpp || exit 1
mkdir -p captest
taskset -c 2-5 nice -n 19 python3 -u controls_cap.py --binary ./cover --random 300 --count 0 --irr 40 --workers 4 > captest/controls.txt 2>&1
echo "controls exit $?" >> captest/controls.txt
for m in 7 14 21; do
  set_moduli=$(python3 -c "b=[d for d in range(2,85) if 5040%d==0]; print(' '.join(str(d) for d in b if d not in (2,4,8,12,$m)))")
  /usr/bin/time -v taskset -c 2-5 nice -n 19 ./cover --prefix 13 --cache-max 200000 solve $set_moduli > captest/minus_$m.txt 2> captest/minus_$m.time
  grep -o 'verdict=[A-Z_]*\|seconds=[0-9.]*' captest/minus_$m.txt | tr '\n' ' ' >> captest/summary.txt
  grep 'Maximum resident' captest/minus_$m.time >> captest/summary.txt
done
cover_set="4 5 6 7 8 10 12 14 15 16 18 20 21 24 28 30 35 36 40 42 45 56 60 63 70 72 80"
taskset -c 2-5 nice -n 19 ./cover --prefix 13 --cache-max 1000 solve $cover_set > captest/covering.txt 2>&1
grep -o 'verdict=[A-Z_]*\|verify=[A-Z]*' captest/covering.txt | tr '\n' ' ' >> captest/summary.txt
echo DONE >> captest/summary.txt
