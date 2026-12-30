#!/bin/bash
cd ~/jobs/ref711
declare -A M=([1]=2 [2]=3 [3]=5 [4]=7 [5]=9 [6]=11 [7]=13 [8]=15 [9]=17 [10]=19 [11]=21 [12]=23 [13]=25 [14]=27 [15]=29 [16]=31)
for n in $(seq 1 16); do
  for t in $(seq 1 $((M[$n]+1))); do
    b=$(./brute711 $n $t | sed "s/.*deficient=//")
    c=$(./crt711 $n $t 0 999999999999 | sed "s/.*deficient=\([0-9]*\).*/\1/")
    if [ "$b" = "$c" ]; then echo "OK n=$n t=$t count=$b"; else echo "MISMATCH n=$n t=$t brute=$b crt=$c"; fi
  done
done
echo SMALL_SWEEP_DONE
