#!/bin/bash
cd ~/ref301/work
for spec in "$@"; do
  n=${spec%:*}
  k=${spec#*:}
  /usr/bin/time -f "wall %e maxrss %M" ../hs2 $n $k ../data/pool_$n.txt > hs2_${n}_${k}.out 2>&1
done
