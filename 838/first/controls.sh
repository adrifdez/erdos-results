#!/bin/bash
set -u
mkdir -p results
g++ -O3 -march=native -std=c++17 -pthread -o chain_search chain_search.cpp
g++ -O3 -march=native -std=c++17 -pthread -o chain_broken chain_search_brokenweight.cpp
sha256sum chain_search.cpp chain_search_brokenweight.cpp chain_search chain_broken > results/provenance.txt
g++ --version | head -1 >> results/provenance.txt
run() {
    local name=$1; shift
    if [ ! -f results/$name.done ]; then
        nice -n 10 /usr/bin/time -f "%e s %U user %M KB" "$@" > results/$name.log 2> results/$name.time
        echo $? > results/$name.done
    fi
}
run unrestricted9 ./chain_search 9 1000000000 4
run f10_244 ./chain_search 10 244 4
run f10_245 ./chain_search 10 245 4
run f11_349 ./chain_search 11 349 4
run f11_350 ./chain_search 11 350 4
run n12_486 ./chain_search 12 486 4
run n14_886 ./chain_search 14 886 4
run broken_f10_245 ./chain_broken 10 245 4
run broken_f11_350 ./chain_broken 11 350 4
run broken_n12_487 ./chain_broken 12 487 4
for f in results/*.log; do echo "== $f"; grep -E '^size=|histogram' "$f" | tail -4; done > results/summary.txt
exit 0
