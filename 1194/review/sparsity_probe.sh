#!/bin/bash
cd ~/ref1194
until grep -q MASTER2_DONE master2.log; do sleep 30; done
for c in "10 4 1" "14 9 2" "16 5 1" "19 5 1" "20 6 1" "25 13 2" "30 8 1" "35 9 1" "40 9 1" "45 10 1" "50 10 1"; do
  set -- $c
  for mode in strict nonstrict; do
    a=$(taskset -c 0-7 nice -n 5 ./search $1 $2 $3 $mode -quiet | grep -o "found=[0-9]* recheck_failures=[0-9]* nodes=[0-9]*")
    b=$(taskset -c 0-7 nice -n 5 ./search $1 $2 $3 $mode -quiet -broken 3 | grep -o "found=[0-9]* recheck_failures=[0-9]* nodes=[0-9]*")
    c=$(taskset -c 0-7 nice -n 5 ./search2 $1 $2 $3 $mode | grep -o "cores=[0-9]* nodes=[0-9]*")
    d=$(taskset -c 0-7 nice -n 5 ./search2 $1 $2 $3 $mode -broken 3 | grep -o "cores=[0-9]* nodes=[0-9]*")
    echo "N=$1 R=$2/$3 $mode | search: $a | search broken3: $b | search2: $c | search2 broken3: $d"
  done
done
echo PROBE_DONE
