#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
root="$(cd "$(dirname "$0")" && pwd)"
cd "$root"
work="$(mktemp -d "$root/tmp/controls.XXXXXX")"

recover() {
  local label="$1" size="$2" minimum_chi="$3" triples="$4" tried=0 recovered=0 produced=0
  while read -r base target alpha; do
    tried=$((tried + 1))
    echo "$base" | nice bin/extend_by_independent_set --maximal --size "$size" --min-chi "$minimum_chi" --max-alpha "$alpha" 2> /dev/null \
      | nauty-labelg -q | sort -u > "$work/output"
    produced=$((produced + $(wc -l < "$work/output")))
    if grep -qxF "$(echo "$target" | nauty-labelg -q)" "$work/output"; then recovered=$((recovered + 1)); fi
  done < "$triples"
  echo "$label, size $size, chi >= $minimum_chi: recovered $recovered of $tried, graphs produced $produced"
  [ "$recovered" = "$tried" ] && [ "$tried" -gt 0 ] || { echo "CONTROL FAILED" >&2; exit 1; }
}

while read -r seed; do
  bin/make_control_graphs random 22 6 "${GRAPHS:-10}" "$seed" > "$work/random22"
  for size in 4 5 6; do
    bin/make_control_graphs strip "$size" 2 5 "$seed" < "$work/random22" > "$work/triples"
    [ -s "$work/triples" ] && recover "random maximal graphs on 22 vertices, seed $seed" "$size" 6 "$work/triples"
  done
done < <(seq 1 "${SEEDS:-3}")

bin/seven_chromatic_circulants 2> /dev/null > "$work/circulants"
bin/make_control_graphs shrink 7 29 200 1 < "$work/circulants" 2> /dev/null | awk 'NR <= 2' > "$work/seven"
for size in 4 5; do
  bin/make_control_graphs strip "$size" 1 6 1 < "$work/seven" > "$work/triples"
  recover "7-chromatic graphs on 29 vertices" "$size" 7 "$work/triples"
done
rm -rf "$work"
