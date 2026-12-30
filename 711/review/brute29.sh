#!/bin/bash
cd ~/jobs/ref711
mkdir -p brute29
lane() {
  while read n t lo hi; do
    ./brute711 $n $t $lo $hi -o brute29/n${n}_t${t}_${lo}.def > brute29/n${n}_t${t}_${lo}.log 2>&1
  done
}
lane < brute29_lane1.txt &
lane < brute29_lane2.txt &
wait
echo BRUTE29_DONE > brute29_done.txt
