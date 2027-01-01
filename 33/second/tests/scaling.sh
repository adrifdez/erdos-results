#!/bin/bash
set -u
here=$(cd "$(dirname "$0")" && pwd)
root=$(dirname "$here")
src=$root/src
out=$here/out
work=${WORK:-$here/build/scaling}
cachebits=${CACHEBITS:-26}
k=${K:-24}
n=${N:-199}
mkdir -p "$out" "$work"
g++ -O3 -march=native -std=c++17 -pthread -o "$work/sq2" "$src/sq2.cpp" || exit 1
log=$out/scaling.txt
echo "scaling $(date -u +%FT%TZ) k=$k N=$n cachebits=$cachebits cpu=$(grep -m1 'model name' /proc/cpuinfo | cut -d: -f2)" | tee -a "$log"
for threads in ${THREAD_LIST:-1 2 3 6}; do
    "$work/sq2" run "$k" "$n" "$threads" 10 - cachebits="$cachebits" > "$work/t$threads.out" 2> "$work/t$threads.err"
    echo "threads=$threads $(grep '^elapsed' "$work/t$threads.err") | $(grep '^RESULT' "$work/t$threads.out")" | tee -a "$log"
done
