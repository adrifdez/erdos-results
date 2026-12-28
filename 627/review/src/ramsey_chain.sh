#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
R="taskset -c 0-7 nice -n 10"
[ -s R1 ] || echo '@' > R1
for n in $(seq 2 18); do
  [ -e "R$n" ] && continue
  split -n l/2 "R$((n - 1))" part.
  for p in part.aa part.ab; do $R ../grow 1 1 3 3 any < "$p" 2> /dev/null | nauty-labelg -q | sort -u > "$p.out" & done
  wait
  sort -m -u part.*.out > next
  mv next "R$n"
  rm -f part.*
  echo "$n $(wc -l < "R$n")"
done
