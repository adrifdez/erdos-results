#!/bin/bash
cd ~/ref301/work
for spec in "$@"; do
  n=${spec%:*}
  k=${spec#*:}
  /usr/bin/time -f "wall %e maxrss %M" ../hs $n $k ../data/pool_$n.txt > hs_${n}_${k}.out 2>&1
done
