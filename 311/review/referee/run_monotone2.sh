#!/bin/bash
cd "$(dirname "$0")"
while [ ! -f logs/regpub_summary.txt ] || ! grep -q DONE logs/regpub_summary.txt; do sleep 15; done
rm -f logs/monotone2_summary.txt
for pair in "236 237" "256 257" "268 269" "282 283"; do
  set -- $pair
  for n in $1 $2; do
    value=$(grep "^$n " claimed_values_233_285.txt | cut -d' ' -f2)
    [ -f logs/mono2_$n.log ] || ./delta311 $n $value 2 44 5 8e9 all > logs/mono2_$n.log 2>&1
  done
  python3 monotone_check.py $1 $2 logs/mono2_$1.log logs/mono2_$2.log >> logs/monotone2_summary.txt
done
echo DONE >> logs/monotone2_summary.txt
