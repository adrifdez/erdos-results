#!/bin/bash
cd ~/ref301/work
solver=$1
n=$2
k=$3
depth=$4
jobs=$5
shift 5
name=$(echo $solver | sed "s/hs2s/hs2/")
for j in "$@"; do
  /usr/bin/time -f "wall %e maxrss %M" ../$solver $n $k ../data/pool_$n.txt $depth $j $jobs > ${name}_${n}_${k}_j$j.out 2>&1 &
done
wait
