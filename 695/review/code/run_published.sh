#!/bin/bash
set -u
BIN=${1:-./chains_b0}
MAXH=${2:-22}
export OMP_NUM_THREADS=${OMP_NUM_THREADS:-8}
while read -r h m; do
  [ -z "$h" ] && continue
  if [ "$h" -gt "$MAXH" ]; then continue; fi
  if [ "$h" -le 9 ]; then JDS="2 $h"; else JDS="9"; fi
  if [ "$h" -ge 10 ] && [ "$h" -le 20 ]; then JDS="2 8 9"; fi
  for jd in $JDS; do
    T0=$(date +%s.%N)
    OUT=$(nice -n 19 taskset -c 0-7 $BIN $h $m $jd 2>&1)
    T1=$(date +%s.%N)
    TOP=$(echo "$OUT" | grep '^TOP')
    FATAL=$(echo "$OUT" | grep FATAL)
    if [ "$TOP" = "TOP 1: $m" ] && [ -z "$FATAL" ]; then V=PASS; else V=FAIL; fi
    printf "PUB h=%s M=%s jd=%s %s [%s] %.1fs\n" "$h" "$m" "$jd" "$V" "$TOP $FATAL" "$(echo "$T1 - $T0" | bc)"
  done
done < published_values.txt
