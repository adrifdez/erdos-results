#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
R="taskset -c 0-7 nice -n 10"
s="$1"; c="$2"; m="$3"
h=$((m - s)); j=$((m - 2 * s))
w="$(mktemp -d "$PWD/w.XXXX")"
canon() { nauty-labelg -q | sort -u; }
truthplus() { cat "plus$1.txt" 2> /dev/null; }
if [ "$m" = 11 ]; then src=max11.txt; else src="plus$m.txt"; fi
awk -v s="$s" -v x=$((c + 1)) '$11 == 1 && $5 == s && $7 >= x {print $1}' "$src" | canon > "$w/M"
truthplus "$h" | awk -v s="$s" -v x="$c" '$5 <= s && $7 >= x {print $1}' | canon > "$w/H"
truthplus "$h" | awk -v s="$s" -v x="$c" '$5 < s && $7 >= x {print $1}' | canon > "$w/Hr"
$R ../pipe/filter $((s + 1)) $((c - 2)) < "all$j.g6" > "$w/J" 2> /dev/null
$R ../pipe/extend "$w/J" "$s" "$s" "$c" write all 1 2 2> /dev/null | canon > "$w/h1"
sort -u "$w/h1" "$w/Hr" > "$w/h2"
$R ../pipe/extend "$w/J" "$s" "$s" "$c" deepen all 1 2 2> /dev/null | canon > "$w/m1"
$R ../pipe/extend "$w/Hr" "$s" "$s" $((c + 1)) write maximal 1 2 2> /dev/null | canon > "$w/m2"
sort -u "$w/m1" "$w/m2" > "$w/m3"
verdict() { cmp -s "$1" "$2" && echo same || echo "DIFF(-$(comm -23 "$1" "$2" | wc -l) +$(comm -13 "$1" "$2" | wc -l))"; }
line="s=$s chiH>=$c M$m: J $(wc -l < "$w/J") H $(wc -l < "$w/H") M $(wc -l < "$w/M") deep $(wc -l < "$w/m1") ramsey $(wc -l < "$w/m2") | first H $(verdict "$w/H" "$w/h2") M $(verdict "$w/M" "$w/m3")"
if [ "$c" -ge 3 ]; then
  $R ../second/bin/extend_by_independent_set --plus --size "$s" --min-chi "$c" --max-alpha "$s" < "$w/J" 2> /dev/null | canon | sort -u - "$w/Hr" > "$w/g1"
  $R ../second/bin/extend_by_independent_set --maximal --size "$s" --min-chi $((c + 1)) --max-alpha "$s" < "$w/g1" 2> /dev/null | canon > "$w/g2"
  line="$line | second H $(verdict "$w/H" "$w/g1") M $(verdict "$w/M" "$w/g2")"
fi
echo "$line"
rm -rf "$w"
