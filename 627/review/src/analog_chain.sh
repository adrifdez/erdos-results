#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
R="taskset -c 0-7 nice -n 10"
s="$1"; x="$2"; m="$3"
k=$((m - s))
w="$(mktemp -d "$PWD/w.XXXX")"
canon() { nauty-labelg -q | sort -u; }
if [ "$m" = 11 ]; then src=max11.txt; else src="plus$m.txt"; fi
awk -v s="$s" -v x="$x" '$11 == 1 && $5 == s && $7 >= x {print $1}' "$src" | canon > "$w/G"
awk -v s="$s" -v x=$((x - 1)) '$5 <= s && $7 >= x {print $1}' "plus$k.txt" | canon > "$w/K"
awk -v s="$s" -v x=$((x - 1)) '$11 == 1 && $5 <= s && $7 >= x {print $1}' "plus$k.txt" | canon > "$w/M"
cp ../pipe/shrink "$w/shrink"
(cd "$w" && $R bash ../../pipe/shrink_all.sh M "$s" $((x - 1)) K1 2 > /dev/null)
$R ../pipe/finish "$w/K1" "$s" "$s" "$x" 2 2> /dev/null | canon > "$w/G1"
mkdir -p ../second/tmp
$R ../second/closure.sh "$w/M" "$w/K2" $((x - 1)) "$s" 2 2> /dev/null
$R ../second/bin/extend_by_independent_set --maximal --size "$s" --min-chi "$x" --max-alpha "$s" < "$w/K2" 2> /dev/null | canon > "$w/G2"
verdict() { cmp -s "$1" "$2" && echo same || echo "DIFF(-$(comm -23 "$1" "$2" | wc -l) +$(comm -13 "$1" "$2" | wc -l))"; }
echo "s=$s chiG>=$x G$m: M $(wc -l < "$w/M") K $(wc -l < "$w/K") G $(wc -l < "$w/G") | first K $(verdict "$w/K" "$w/K1") G $(verdict "$w/G" "$w/G1") | second K $(verdict "$w/K" "$w/K2") G $(verdict "$w/G" "$w/G2")"
rm -rf "$w"
