#!/usr/bin/env bash
set -euo pipefail
tables="${TABLES:-../data/tables}"
chains="${CHAINS:-../data/chains}"
last="${1:?usage: compare.sh N}"
status=0
for terms in 6 7 8 9 10; do
  first="$(awk -v n="$last" '$2 <= n { print $2, $4 }' "$tables/k$terms.txt" | sort -n)"
  second="$(awk -v n="$last" '$1 <= n { print $1, $1 - $2 + 1 }' "$chains/k$terms/minimum.txt" | sort -n)"
  [ "$(wc -l <<< "$first")" = "$last" ] || { echo "k=$terms: first table incomplete" >&2; exit 1; }
  verdict=EQUAL
  [ "$first" = "$second" ] || { verdict=DIFFERENT; status=1; }
  echo "k=$terms N=1..$last $verdict"
done
exit "$status"
