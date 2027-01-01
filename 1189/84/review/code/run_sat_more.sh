#!/bin/sh
cd "$HOME/ref1189b"
tag=$1
shift
S="3 5 6 7 9 10 14 15 16 18 20 21 24 28 30 35 36 40 42 45 48 56 60 63 70 72 80 84"
: > inst/sat_more_$tag.txt
for s in "$@"; do
  echo $S | tr ' ' '\n' | grep -vx "$s" | tr '\n' ' ' | sed 's/ $//' >> inst/sat_more_$tag.txt
  echo >> inst/sat_more_$tag.txt
done
nice -n 19 taskset -c 0-7 python3 sat_driver.py inst/sat_more_$tag.txt sat/more_$tag --k 5 --par 3 --limit 1800 > val/sat_more_$tag.txt 2>&1
