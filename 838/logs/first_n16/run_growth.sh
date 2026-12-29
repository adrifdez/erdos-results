#!/bin/bash
set -u
mkdir -p results
g++ -O3 -march=native -std=c++17 -pthread -o chain_search chain_search.cpp
sha256sum chain_search.cpp > results/provenance.txt
for T in 1470 1490 1500 1510 1520; do
    [ -f results/chain16_$T.done ] && continue
    timeout 900 nice -n 10 /usr/bin/time -f "%e s %U user %M KB" ./chain_search 16 $T 4 > results/chain16_$T.log 2> results/chain16_$T.time
    code=$?
    echo $code > results/chain16_$T.done
    [ $code -ne 0 ] && break
done
exit 0
