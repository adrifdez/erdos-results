#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
root="$(cd "$(dirname "$0")" && pwd)"
cd "$root"
threads="${THREADS:-4}"
mkdir -p lists tmp

expect() {
  if [ "$2" = "$3" ]; then echo "ok: $1 = $2"; else echo "MISMATCH: $1 = $2, expected $3" >&2; exit 1; fi
}

stage_bases() {
  local order target
  for order in 9 10; do
    target="lists/base$(printf '%02d' "$order")_a4.g6"
    [ -s "$target" ] && continue
    nauty-geng -k -q "$order" | nice bin/select_graphs --min-chi 4 --max-alpha 4 2> /dev/null > "$target.partial"
    mv "$target.partial" "$target"
  done
  expect "J on 9 vertices" "$(wc -l < lists/base09_a4.g6)" 14359
  expect "J on 10 vertices" "$(wc -l < lists/base10_a4.g6)" 694057
}

stage_middle() {
  local worker pids=()
  rm -rf tmp/middle13
  mkdir -p tmp/middle13
  for ((worker = 0; worker < threads; ++worker)); do
    (awk -v n="$threads" -v r="$worker" 'NR % n == r' lists/base09_a4.g6 | nice bin/two_layer_search --print-first-layer 2> /dev/null \
      | nauty-labelg -q | sort -u -S 2G > "tmp/middle13/part_$worker") &
    pids+=($!)
  done
  for pid in "${pids[@]}"; do wait "$pid"; done
  nice bin/select_graphs --plus --min-chi 5 --max-alpha 3 < data/r44_13.g6 2> /dev/null | nauty-labelg -q | sort -u > tmp/middle13/part_ramsey
  expect "H on 13 vertices" "$(sort -m -u tmp/middle13/part_* | wc -l)" 28373583
  rm -rf tmp/middle13
}

stage_maximal() {
  WORKERS="$threads" BASE_SLICES=140 RAMSEY_SLICES=40 EXPECTED_BASES=14359 EXPECTED_RAMSEY=1184231 RUN_DIR="$root/run17" \
    BASE_LIST="$root/lists/base09_a4.g6" RAMSEY_LIST="$root/data/r44_13.g6" ./run.sh > tmp/run17.log
  expect "maximal graphs on 17 vertices with alpha 4" "$(wc -l < run17/maximal18.g6)" 87
  cp run17/maximal18.g6 lists/maximal17_a4.g6
}

stage_closure() {
  local extended
  python3 src/paley_graph.py 17 | nauty-labelg -q > lists/paley17.g6
  cat lists/maximal17_a4.g6 lists/paley17.g6 > tmp/start17.g6
  ./closure.sh tmp/start17.g6 lists/closure17_a4.g6 6 4 "$threads" 2> /dev/null
  expect "closure on 17 vertices" "$(wc -l < lists/closure17_a4.g6)" 1292
  extended="$(nice bin/extend_by_independent_set --maximal --size 4 --min-chi 7 --max-alpha 4 < lists/closure17_a4.g6 2> /dev/null | wc -l)"
  expect "extensions to 21 vertices with chi >= 7" "$extended" 0
}

if [ $# -eq 0 ]; then set -- bases middle maximal closure; fi
for stage in "$@"; do "stage_$stage"; done
