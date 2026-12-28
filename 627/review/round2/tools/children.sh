#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
cd "${OUT:?folder with cpart.00 to cpart.02 and closure_set.g6, next to tools}"
for part in cpart.00 cpart.01 cpart.02; do
  timeout 590 taskset -c 0-7 nice -n 10 ../tools/inspect children 8 4 6 < "$part" > "$part.children" 2> "$part.log"
  timeout 590 taskset -c 0-7 nice -n 10 nauty-labelg -q "$part.children" > "$part.canon"
  echo "$part children $(wc -l < "$part.children") canon $(wc -l < "$part.canon") missing $(sort -u "$part.canon" | comm -23 - closure_set.g6 | wc -l)" >> children_summary.txt
  rm -f "$part.children"
done
echo done >> children_summary.txt
