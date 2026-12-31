#!/bin/bash
cd ~/jobs/ref711
for b in 3 4; do
  for c in "13 23" "17 32" "18 33" "19 38" "22 47" "23 50" "24 50" "25 56" "26 59"; do
    ./crt711 $c 0 999999999999 -b $b
  done
done
