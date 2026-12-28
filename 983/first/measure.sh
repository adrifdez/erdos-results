#!/bin/bash
set -u
here=$(cd "$(dirname "$0")" && pwd)
out=$1
limit=$2
shift 2
mkdir -p "$out"
prime_count() {
  awk -v n="$1" 'BEGIN { c = 0; for (p = 2; p <= n; p++) { q = 1; for (d = 2; d * d <= p; d++) if (p % d == 0) { q = 0; break } c += q } print c }'
}
for n in "$@"; do
  pi=$(prime_count "$n")
  for r in $(seq 0 "$pi"); do
    f=$(printf "%s/n%03d_r%02d.txt" "$out" "$n" "$r")
    if [ ! -f "$f" ]; then
      start=$(date +%s.%N)
      taskset -c 0-7 nice -n 10 timeout "$limit" "$here/bin/solver" one "$n" "$r" "$out"
      status=$?
      if [ "$status" -ne 0 ]; then
        echo "n=$n r=$r status=$status after $(echo "$(date +%s.%N) - $start" | bc) s"
        break
      fi
    fi
    M=$(awk '$1 == "M" { print $2 }' "$f")
    [ "$M" -le "$pi" ] && break
  done
done
