#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
threads="$1"
out=branches
mkdir -p "$out"
unique() { nauty-labelg -q | sort -u; }
base() { nauty-geng -kq "$1" | ./filter "$2" "$3" 2> /dev/null; }
base 7 5 3 > "$out/j7a4.g6"
base 7 6 3 > "$out/j7a5.g6"
base 6 6 3 > "$out/j6a5.g6"
base 8 5 3 > "$out/j8a4.g6"
{ ./extend "$out/j8a4.g6" 4 4 5 write all 1 "$threads"; ./extend "$out/j7a5.g6" 5 5 5 write all 1 "$threads"; ./filter 4 4 < r44_12.g6 | ./plus; } 2> "$out/h12.err" | unique > "$out/h12.g6"
{ ./extend "$out/j7a4.g6" 4 4 5 write all 1 "$threads"; ./extend "$out/j6a5.g6" 5 5 5 write all 1 "$threads"; ./filter 4 4 < r44_11.g6 | ./plus; } 2> "$out/h11.err" | unique > "$out/h11.g6"
wc -l "$out"/j*.g6 "$out"/h1*.g6
echo "16 vertices, chromatic at least 6"
./finish "$out/h12.g6" 4 4 6 "$threads" | unique > "$out/m16a4.g6"
./finish "$out/h11.g6" 5 5 6 "$threads" | unique > "$out/m16a5.g6"
cat "$out/m16a4.g6" "$out/m16a5.g6" r44_16.g6 | unique > "$out/m16.g6"
bash shrink_all.sh "$out/m16.g6" 16 6 "$out/g16.g6" "$threads"
echo "17 vertices, chromatic at least 6, independence 5"
./finish "$out/h12.g6" 5 5 6 "$threads" | unique > "$out/m17a5.g6"
wc -l "$out/m17a5.g6"
cat "$out/m17a5.g6" m17_with_paley.g6 | unique > "$out/m17.g6"
bash shrink_all.sh "$out/m17.g6" 5 6 "$out/g17.g6" "$threads"
echo "22 vertices, chromatic at least 7"
./finish "$out/g16.g6" 6 6 7 "$threads" > "$out/g22a6.g6"
./finish "$out/g17.g6" 5 5 7 "$threads" > "$out/g22a5.g6"
wc -l "$out"/g22a*.g6
echo "controls"
./finish r44_13_plus.g6 4 4 6 "$threads" | unique > "$out/control17.g6"
comm -23 <(nauty-labelg -q m17_ramsey_unique.g6 | sort -u) "$out/control17.g6" | wc -l
wc -l "$out/control17.g6"
comm -23 "$out/control17.g6" <(nauty-labelg -q m17_all.g6 | sort -u) | wc -l
