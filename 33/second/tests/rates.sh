#!/bin/bash
set -u
here=$(cd "$(dirname "$0")" && pwd)
root=$(dirname "$here")
src=$root/src
out=$here/out
work=${WORK:-$here/build/rates}
threads=${THREADS:-6}
cachebits=${CACHEBITS:-26}
prefix28_seconds=${PREFIX28_SECONDS:-180}
prefix30_seconds=${PREFIX30_SECONDS:-1200}
split=10
mkdir -p "$out" "$work"
g++ -O3 -march=native -std=c++17 -pthread -o "$work/sq2" "$src/sq2.cpp" || exit 1
log=$out/rates.txt
echo "rates $(date -u +%FT%TZ) threads=$threads cachebits=$cachebits cpu=$(grep -m1 'model name' /proc/cpuinfo | cut -d: -f2)" | tee -a "$log"

full_run() {
    local name=$1 k=$2 n=$3
    shift 3
    rm -rf "$work/$name"
    local start end
    start=$(date +%s.%N)
    "$work/sq2" run "$k" "$n" "$threads" "$split" "$work/$name" "$@" > "$work/$name.out" 2> "$work/$name.err"
    end=$(date +%s.%N)
    local res stats sum
    res=$(grep '^RESULT' "$work/$name.out")
    stats=$(grep '^elapsed' "$work/$name.err")
    sum=$(python3 "$src/summary.py" "$work/$name" "$k" "$n" "$split" | grep '^RESULT')
    echo "$name k=$k N=$n opts=[$*] wall=$(awk -v s="$start" -v e="$end" 'BEGIN {printf "%.1f", e - s}')s | $stats | sq2: $res | summary: $sum" | tee -a "$log"
}

prefix_run() {
    local name=$1 k=$2 n=$3 seconds=$4
    [ "$seconds" -gt 0 ] || return 0
    rm -rf "$work/$name"
    timeout -s TERM "$seconds" "$work/sq2" run "$k" "$n" "$threads" "$split" "$work/$name" > "$work/$name.out" 2> "$work/$name.err"
    local done
    done=$(ls "$work/$name" | grep -c '\.res$')
    echo "$name k=$k N=$n prefix of ${seconds}s: pieces_done=$done $(tail -1 "$work/$name.err")" | tee -a "$log"
}

[ "${SKIP_FULL:-0}" = 1 ] || {
    full_run k24_default 24 199
    full_run k24_ascent_only 24 199 lagrange=0
    full_run k24_no_cache 24 199 cachebits=0
    full_run k26 26 230
    full_run k27 27 248
}
[ "${SKIP_PREFIX:-0}" = 1 ] || {
    prefix_run k28_prefix 28 259 "$prefix28_seconds"
    prefix_run k30_prefix 30 294 "$prefix30_seconds"
}
python3 "$here/prefix_estimate.py" "$work" "$threads" | tee -a "$log"
