#!/bin/bash
cd ~/jobs/ref711
lane() {
  while read n t lo hi; do
    ./brute711 $n $t $lo $hi -o brute29/n${n}_t${t}_${lo}.def > brute29/n${n}_t${t}_${lo}.log 2>&1
  done
}
for k in 3 4 5 6; do lane < brute29_lane$k.txt & done
wait
echo BRUTE29B_DONE > brute29b_done.txt
