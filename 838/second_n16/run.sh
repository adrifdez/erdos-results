#!/bin/bash
set -u
cd "$(dirname "$0")"
mkdir -p out
g++ -O3 -march=native -std=c++17 -pthread -o search search.cpp || exit 2
sha256sum search.cpp ../second/search.cpp > out/provenance.txt
if [ ! -f out/controls.done ]; then
    ( cd ../second && BIN=../second_n16/search THREADS=6 OUT=../second_n16/out/controls bash controls.sh > ../second_n16/out/controls.out 2>&1 )
    echo $? > out/controls.done
fi
if [ ! -f out/witness.done ]; then
    ./search points ../data/witness16_1530.txt > out/witness16.log 2>&1
    echo $? > out/witness.done
fi
if [ ! -f out/reg15.done ]; then
    rm -rf out/reg15
    /usr/bin/time -v ./search 15 1156 6 out/reg15 > out/reg15.log 2> out/reg15.time
    echo $? > out/reg15.done
    awk '$1 ~ /^[0-9]+$/ { print $1, $2, $3, $4, $5 }' ../data/second/n15_t1156/table.txt > out/reg15_ref_cols.txt
    awk '$1 ~ /^[0-9]+$/ { print $1, $2, $3, $4, $5 }' out/reg15/table.txt > out/reg15_new_cols.txt
    if cmp -s out/reg15_ref_cols.txt out/reg15_new_cols.txt && cmp -s ../data/second/n15_t1156/kept_14.txt out/reg15/kept_14.txt; then
        echo SAME > out/reg15.cmp
    else
        echo DIFFERENT > out/reg15.cmp
    fi
fi
if [ ! -f out/n16_t1500.done ]; then
    rm -rf out/n16_t1500
    /usr/bin/time -v ./search 16 1500 8 out/n16_t1500 > out/n16_t1500.log 2> out/n16_t1500.time
    echo $? > out/n16_t1500.done
fi
exit 0
