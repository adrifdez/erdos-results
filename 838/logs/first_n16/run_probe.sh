#!/bin/bash
set -u
mkdir -p results
g++ -O3 -march=native -std=c++17 -pthread -o chain_search chain_search.cpp
g++ -O3 -march=native -std=c++17 -o sa sa.cpp
sha256sum chain_search.cpp sa.cpp > results/provenance.txt
anneal() {
    for seed in 1 2 3 4; do
        timeout 480 nice -n 10 ./sa random 4000000 $seed 20.0 0 results/sa_r$seed.rec 16 > results/sa_r$seed.out 2> results/sa_r$seed.err
    done
    for seed in 5 6; do
        cp witness1167.txt w16_$seed.txt
        echo "$((seed * 123457 % 1000000)) $((seed * 654321 % 1000000))" >> w16_$seed.txt
        timeout 480 nice -n 10 ./sa w16_$seed.txt 4000000 $seed 5.0 0 results/sa_w$seed.rec > results/sa_w$seed.out 2> results/sa_w$seed.err
    done
}
anneal &
timeout 1500 nice -n 10 /usr/bin/time -f "%e s %U user %M KB" ./chain_search 16 1450 3 > results/chain16_1450.log 2> results/chain16_1450.time
wait
exit 0
