#!/bin/sh
cd "$(dirname "$0")"
procs=${1:-7}
./bigrun.sh n31_strict 31 1013 784 1 1 9 64 $procs
./bigrun.sh n31_nonstrict_all 31 1013 784 0 0 9 64 $procs
./bigrun.sh n32_strict 32 885 676 1 1 9 128 $procs
./bigrun.sh n32_nonstrict_all 32 885 676 0 0 9 128 $procs
./bigrun.sh n33_strict 33 1112 841 1 1 10 256 $procs
./bigrun.sh n33_nonstrict_all 33 1112 841 0 0 10 256 $procs
./bigrun.sh n34_strict 34 1201 900 1 1 10 512 $procs
./bigrun.sh n34_nonstrict_all 34 1201 900 0 0 10 512 $procs
echo ALLDONE
