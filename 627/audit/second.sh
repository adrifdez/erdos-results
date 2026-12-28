#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
second="${SECOND:?folder of the second program}"
run="$second/run18"
failures=0
check() { if eval "$2"; then echo "OK $1"; else echo "FAILED $1"; failures=$((failures + 1)); fi; }
lines() { wc -l < "$1"; }
valid18() { awk 'length($0) != 27 || $0 !~ /^Q[?-~]+$/ { bad++ } END { exit bad > 0 }' "$1"; }

check "settings name 7000 base slices and 56 Ramsey slices" 'grep -q "^base_slices=7000 ramsey_slices=56 " "$run/settings"'
check "base list unchanged since the start" 'grep -q "bases=$(md5sum < "$second/lists/base10_a4.g6") ramsey=$(md5sum < "$second/data/r44_14.g6")$" "$run/settings"'
check "694057 bases and 130816 Ramsey graphs" '[ "$(lines "$second/lists/base10_a4.g6")" = 694057 ] && [ "$(lines "$second/data/r44_14.g6")" = 130816 ]'
check "7056 finished slices, none failed, none left half done" '[ "$(ls "$run/done" | wc -l)" = 7056 ] && [ -z "$(ls "$run/failed")" ] && [ -z "$(ls "$run/partial")" ]'
bad=0
for ((index = 0; index < 7000; ++index)); do
  name=base_$(printf '%05d' "$index")
  read -r reads emitted < <(awk '$1 == "bases" { print $2, $NF }' "$run/done/$name.log")
  expected=$(( 694057 / 7000 + (index != 0 && index <= 694057 % 7000) ))
  found=$(lines "$run/found/$name.g6")
  { [ "$reads" = "$expected" ] && [ "$found" -le "$emitted" ] && { [ "$emitted" = 0 ] || [ "$found" -gt 0 ]; }; } || { echo "slice $name: reads $reads of $expected, emitted $emitted, found $found"; bad=$((bad + 1)); }
done
for ((index = 0; index < 56; ++index)); do
  name=ramsey_$(printf '%05d' "$index")
  read -r reads emitted < <(awk '$1 == "read" { print $2, $NF }' "$run/done/$name.log")
  expected=$(( 130816 / 56 + (index != 0 && index <= 130816 % 56) ))
  found=$(lines "$run/found/$name.g6")
  { [ "$reads" = "$expected" ] && [ "$found" -le "$emitted" ] && { [ "$emitted" = 0 ] || [ "$found" -gt 0 ]; }; } || { echo "slice $name: reads $reads of $expected, emitted $emitted, found $found"; bad=$((bad + 1)); }
done
check "every slice read its share and kept what it emitted" '[ "$bad" = 0 ]'
check "found graphs are graph6 lines for 18 vertices" 'cat "$run"/found/*.g6 | valid18 /dev/stdin'
check "maximal18 is the union of the found graphs" '[ "$(cat "$run"/found/*.g6 | sort -u | sha256sum)" = "$(sha256sum < "$run/maximal18.g6")" ]'
check "19029 maximal graphs" '[ "$(lines "$run/maximal18.g6")" = 19029 ]'
check "closure has 2741335 graphs for 18 vertices and contains every maximal graph" '[ "$(lines "$run/closure18.g6")" = 2741335 ] && valid18 "$run/closure18.g6" && [ "$(sort -u "$run/closure18.g6" "$run/maximal18.g6" | wc -l)" = 2741335 ]'
check "no 22-vertex graph with alpha 4" '[ -f "$run/order22_alpha4.g6" ] && [ ! -s "$run/order22_alpha4.g6" ]'
echo "failures $failures"
exit "$((failures > 0))"
