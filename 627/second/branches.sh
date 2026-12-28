#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
root="$(cd "$(dirname "$0")" && pwd)"
cd "$root"
threads="${THREADS:-4}"
work="$root/branches"
mkdir -p "$work" "$root/tmp"

canonical() { nauty-labelg -q | sort -u; }

extend() {
  local input="$1" output="$2"
  shift 2
  local scratch pids=() index
  scratch="$(mktemp -d "$root/tmp/extend.XXXXXX")"
  for ((index = 0; index < threads; ++index)); do
    (awk -v n="$threads" -v r="$index" 'NR % n == r' "$input" \
      | nice "$root/bin/extend_by_independent_set" "$@" 2> "$scratch/log.$index" | canonical > "$scratch/part.$index") &
    pids+=($!)
  done
  for pid in "${pids[@]}"; do wait "$pid"; done
  local inputs reads
  inputs="$(wc -l < "$input")"
  reads="$(awk '{ total += $2 } END { print total }' "$scratch"/log.*)"
  if [ "$inputs" != "$reads" ]; then
    echo "extend: read $reads of $inputs graphs from $input" >&2
    exit 1
  fi
  sort -m -u "$scratch"/part.* > "$output"
  rm -rf "$scratch"
  echo "$(basename "$output"): $(wc -l < "$output")"
}

select_into() {
  local input="$1" output="$2"
  shift 2
  nice "$root/bin/select_graphs" "$@" < "$input" 2> /dev/null | canonical > "$output"
  echo "$(basename "$output"): $(wc -l < "$output")"
}

for order in 7 8; do nauty-geng -k -q "$order" > "$work/k4free_$order.g6"; done
select_into "$work/k4free_7.g6" "$work/base7_a5.g6" --min-chi 4 --max-alpha 5
select_into "$work/k4free_8.g6" "$work/base8_a4.g6" --min-chi 4 --max-alpha 4
select_into "$work/k4free_8.g6" "$work/base8_any.g6" --min-chi 4

extend "$work/base7_a5.g6" "$work/middle12_from7.g6" --plus --size 5 --min-chi 5 --max-alpha 5
extend "$work/base8_a4.g6" "$work/middle12_from8.g6" --plus --size 4 --min-chi 5 --max-alpha 4
select_into "$root/data/r44_12.g6" "$work/middle12_ramsey.g6" --plus --min-chi 5 --max-alpha 3
extend "$work/base8_any.g6" "$work/middle11.g6" --any --size 3 --min-chi 5

sort -m -u "$work/middle12_from8.g6" "$work/middle12_ramsey.g6" > "$work/middle12_a4.g6"
sort -m -u "$work/middle12_a4.g6" "$work/middle12_from7.g6" > "$work/middle12_a5.g6"
wc -l "$work/middle12_a4.g6" "$work/middle12_a5.g6"

extend "$work/middle12_a5.g6" "$work/maximal17_a5.g6" --maximal --size 5 --min-chi 6 --max-alpha 5
cat "$root/lists/maximal17_a4.g6" "$root/lists/paley17.g6" "$work/maximal17_a5.g6" | sort -u > "$work/maximal17_all.g6"
echo "maximal17_all: $(wc -l < "$work/maximal17_all.g6")"
./closure.sh "$work/maximal17_all.g6" "$work/closure17_a5.g6" 6 5 "$threads"
extend "$work/closure17_a5.g6" "$work/order22_alpha5.g6" --maximal --size 5 --min-chi 7

nauty-labelg -q "$root/data/r44_16.g6" | sort -u > "$work/ramsey16.g6"
extend "$work/middle12_a4.g6" "$work/maximal16_a4.g6" --maximal --size 4 --min-chi 6 --max-alpha 4
extend "$work/middle11.g6" "$work/maximal16_a5.g6" --maximal --size 5 --min-chi 6
select_into "$work/ramsey16.g6" "$work/maximal16_a3.g6" --maximal --min-chi 6 --max-alpha 3
sort -m -u "$work"/maximal16_a[345].g6 > "$work/maximal16_all.g6"
echo "maximal16_all: $(wc -l < "$work/maximal16_all.g6")"
./closure.sh "$work/maximal16_all.g6" "$work/closure16.g6" 6 16 "$threads"
extend "$work/closure16.g6" "$work/order22_alpha6.g6" --maximal --size 6 --min-chi 7

echo "22 vertices, chi >= 7: alpha 5 gives $(wc -l < "$work/order22_alpha5.g6"), alpha 6 or more gives $(wc -l < "$work/order22_alpha6.g6")"
