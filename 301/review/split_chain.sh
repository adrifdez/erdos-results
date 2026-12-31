#!/bin/bash
cd ~/ref301/work
solver=$1
jobs=$2
depth=$3
shift 3
for spec in "$@"; do
  n=${spec%:*}
  k=${spec#*:}
  for j in $(seq 0 $((jobs-1))); do
    /usr/bin/time -f "wall %e maxrss %M" ../$solver $n $k ../data/pool_$n.txt $depth $j $jobs > $(echo $solver | sed "s/hs2s/hs2/")_${n}_${k}_j$j.out 2>&1 &
  done
  wait
done
