#!/bin/bash
set -u
mkdir -p results
g++ -O3 -march=native -std=c++17 -pthread -o search search.cpp
g++ -O3 -march=native -std=c++17 -pthread -o chain_search chain_search.cpp
sha256sum search.cpp chain_search.cpp > results/provenance.txt
if [ ! -f results/p2_1490.done ]; then
    ( timeout 7200 nice -n 10 /usr/bin/time -v ./search 16 1490 6 state_p2_1490 > results/p2_1490.log 2> results/p2_1490.time; echo $? > results/p2_1490.done ) &
fi
if [ ! -f results/p1_1500.done ]; then
    ( timeout 7200 nice -n 10 /usr/bin/time -f "%e s %U user %M KB" ./chain_search 16 1500 2 > results/p1_1500.log 2> results/p1_1500.time; echo $? > results/p1_1500.done ) &
fi
wait
cp state_p2_1490/table.txt results/p2_1490_table.txt 2>/dev/null
exit 0
