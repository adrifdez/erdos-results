#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
if [ $# -ne 5 ]; then
  echo "usage: closure.sh <input.g6> <output.g6> <min chi> <max alpha> <threads>" >&2
  exit 2
fi
input="$1"; output="$2"; minimum_chi="$3"; maximum_alpha="$4"; threads="$5"
root="$(cd "$(dirname "$0")" && pwd)"
work="$(mktemp -d "$root/tmp/closure.XXXXXX")"
nauty-labelg -q "$input" | sort -u > "$work/level"
cp "$work/level" "$work/all"
round=0
while [ -s "$work/level" ]; do
  echo "round $round: $(wc -l < "$work/level") new, $(wc -l < "$work/all") total" >&2
  rm -f "$work"/part.* "$work"/next.*
  split -n "r/$threads" "$work/level" "$work/part."
  pids=()
  for part in "$work"/part.*; do
    (nice "$root/bin/remove_one_edge" "$minimum_chi" "$maximum_alpha" < "$part" | nauty-labelg -q | sort -u > "${part/part./next.}") &
    pids+=($!)
  done
  for pid in "${pids[@]}"; do wait "$pid"; done
  sort -m -u "$work"/next.* > "$work/found"
  comm -23 "$work/found" "$work/all" > "$work/level"
  sort -m -u "$work/all" "$work/level" > "$work/merged"
  mv "$work/merged" "$work/all"
  round=$((round + 1))
done
mv "$work/all" "$output"
rm -rf "$work"
echo "closure: $(wc -l < "$output") graphs" >&2
