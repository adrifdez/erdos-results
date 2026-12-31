#!/bin/sh
cd "$(dirname "$0")"
procs=${1:-7}
./bigrun36.sh n36_strict 36 722 529 1 1 10 2048 $procs
python3 -I aggregate.py runs/n36_strict 2048 > n36_strict.summary
./bigrun36.sh n36_nonstrict_all 36 722 529 0 0 10 2048 $procs
python3 -I aggregate.py runs/n36_nonstrict_all 2048 > n36_nonstrict_all.summary
./simplerun36.sh simple_n36_strict_sample 36 722 529 1 10 2048 $procs 0 16
python3 -I compare36.py runs/n36_strict runs/simple_n36_strict_sample 10 > cmp_n36_sample.out
echo ALLDONE > run36.done
