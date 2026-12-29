#!/bin/bash
set -u
mkdir -p results
g++ -O3 -march=native -std=c++17 -o sa sa.cpp
sha256sum sa.cpp > results/provenance.txt
for seed in 5 6; do
    cp witness1167.txt w16_$seed.txt
    echo "$((seed * 123457 % 1000000)) $((seed * 654321 % 1000000))" >> w16_$seed.txt
    nice -n 10 ./sa w16_$seed.txt 4000000 $seed 5.0 1530 results/sa_w$seed.rec > results/sa_w$seed.out 2> results/sa_w$seed.err
done
for seed in 2 3; do
    nice -n 10 ./sa random 4000000 $seed 20.0 1530 results/sa_r$seed.rec 16 > results/sa_r$seed.out 2> results/sa_r$seed.err
done
exit 0
