#!/bin/bash
cd "$(dirname "$0")"
ulimit -v 40000000
pin="taskset -c 8-15 nice -n 19"
out=logs286
value_of() { grep -h "^$1 " claimed_values_286_295.txt claimed_values_233_285.txt | head -1 | cut -d' ' -f2; }
for n in 288 289 290 291 292 293 294 295; do
  $pin ./delta311 $n $(value_of $n) 2 44 6 8e9 all > $out/Aall_$n.log 2>&1
done
for pair in "288 289" "290 291" "292 293" "294 295"; do
  set -- $pair
  python3 monotone_check.py $1 $2 $out/Aall_$1.log $out/Aall_$2.log >> $out/monotone_286_295.txt
done
echo DONE >> $out/monotone_286_295.txt
