#!/bin/bash
set -u
mkdir -p results
cd src
g++ -O3 -march=native -std=c++17 -pthread -o search search.cpp || exit 2
cd ..
sha256sum src/search.cpp ../../second/search.cpp 2>/dev/null > results/provenance.txt
sha256sum src/search.cpp >> results/provenance.txt
if [ ! -f results/controls.done ]; then
    ( cd src && BIN=./search THREADS=6 OUT=../results/controls bash controls.sh > ../results/controls.out 2>&1 )
    echo $? > results/controls.done
fi
if [ ! -f results/witness.done ]; then
    src/search points src/witness16_1530.txt > results/witness16.log 2>&1
    echo $? > results/witness.done
fi
if [ ! -f results/reg15.done ]; then
    rm -rf results/reg15
    /usr/bin/time -v src/search 15 1156 6 results/reg15 > results/reg15.log 2> results/reg15.time
    echo $? > results/reg15.done
    awk '$1 ~ /^[0-9]+$/ { print $1, $2, $3, $4, $5 }' ref/n15_t1156_table.txt > results/reg15_ref_cols.txt
    awk '$1 ~ /^[0-9]+$/ { print $1, $2, $3, $4, $5 }' results/reg15/table.txt > results/reg15_new_cols.txt
    if cmp -s results/reg15_ref_cols.txt results/reg15_new_cols.txt && cmp -s ref/n15_t1156_kept_14.txt results/reg15/kept_14.txt; then
        echo SAME > results/reg15.cmp
    else
        echo DIFFERENT > results/reg15.cmp
    fi
fi
if [ ! -f results/n16_t1500.done ]; then
    rm -rf results/n16_t1500
    timeout 10800 /usr/bin/time -v src/search 16 1500 8 results/n16_t1500 > results/n16_t1500.log 2> results/n16_t1500.time
    echo $? > results/n16_t1500.done
fi
exit 0
