#!/bin/bash
cd ~/ref1194
run() {
  n=$1; p=$2; q=$3; mode=$4
  if [ "$mode" = nonstrict ]; then t=$(( p*n/q - 1 )); else t=$(( (p*n+q-1)/q - 2 )); fi
  a=$(taskset -c 0-7 nice -n 5 ./search $n $p $q $mode -quiet | grep -o "found=[0-9]* recheck_failures=[0-9]*")
  b=$(taskset -c 0-7 nice -n 5 ./search $n $p $q $mode -quiet -smallest | grep -o "found=[0-9]* recheck_failures=[0-9]*")
  c=$(taskset -c 0-7 nice -n 5 ./search2 $n $p $q $mode | grep -o "cores=[0-9]*")
  d=$(taskset -c 0-7 nice -n 5 ./brute $n $t $p $q $mode | grep -o "cores_within_bound([^)]*)=[0-9]*")
  echo "N=$n R=$p/$q $mode T=$t | mrv: $a | smallest: $b | search2: $c | brute: $d"
}
run 5 3 1 nonstrict
run 8 3 1 nonstrict
run 10 4 1 nonstrict
run 10 4 1 strict
run 12 7 2 nonstrict
run 13 31 10 nonstrict
run 14 4 1 nonstrict
run 14 9 2 strict
run 15 9 2 nonstrict
run 16 5 1 nonstrict
run 17 9 2 nonstrict
run 18 5 1 strict
run 19 5 1 nonstrict
