#!/bin/bash
cd ~/jobs/ref711
n=$1; shift
fmax=$1; shift
for t in "$@"; do
  ./brute711 $n $t
  for f in $(seq 0 $fmax); do ./crt711 $n $t 0 999999999999 -f $f; done
done
