#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
list="$1"; amax="$2"; chi="$3"; part="$4"
R="taskset -c 0-7 nice -n 10"
for chunk in $(ls c.* | awk -v p="$part" 'NR % 2 == p'); do
  $R ../peel "$amax" "$chi" < "$chunk" | nauty-labelg -q | sort -u | comm -23 - "$list" | wc -l >> "escaped.$part"
  wc -l < "$chunk" >> "handled.$part"
  rm "$chunk"
done
