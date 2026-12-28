#!/usr/bin/env bash
set -uo pipefail
root="$1"; tools="$2"
work="$root/fix"; rm -rf "$work"; mkdir "$work"; cp -r "$root/public/certify" "$root/public/data" "$root/public/verify" "$root/public/search" "$work/"
report() { echo "$1: exit $2"; }
cd "$work/certify"
echo "== check_all"
./check_all.sh 12 > /dev/null 2>&1; report "no TOOLS" $?
TOOLS="$tools" TERMS=7 WORKERS=1 ./check_all.sh 12 2>&1 | tail -1; report "no chains folder" "${PIPESTATUS[0]}"
cp -r "$root/public/chains" chains
TOOLS="$tools" TERMS="7 10" WORKERS=1 ./check_all.sh 12 | cut -c1-90; report "true bounds" "${PIPESTATUS[0]}"
mkdir "$work/low"; for k in 6 7 8 9 10; do awk '{ $4 = $4 - 1; print }' ../data/tables/k$k.txt > "$work/low/k$k.txt"; done
TABLES="$work/low" TOOLS="$tools" TERMS="7 10" WORKERS=1 ./check_all.sh 12 > "$work/low.out" 2>&1; code=$?; report "false bounds, printed lines $(wc -l < "$work/low.out")" "$code"
TABLES=/nonexistent TOOLS="$tools" TERMS=7 ./check_all.sh 12 > /dev/null 2>&1; report "no tables" $?
echo "== compare"
./compare.sh 23 > "$work/compare.out" 2>&1; code=$?; report "public archive: $(tail -1 "$work/compare.out" | cut -c1-90)" "$code"
for k in 6 7 8 9 10; do awk '{ print $2, $2 - $4 + 1 }' ../data/tables/k$k.txt > chains/k$k/minimum.txt; done
./compare.sh 23 | tail -1; report "matching" "${PIPESTATUS[0]}"
TABLES=/nonexistent ./compare.sh 23 > /dev/null 2>&1; report "no tables" $?
sed -i '$d' chains/k8/minimum.txt; ./compare.sh 23 > /dev/null 2>&1; report "short second table" $?
awk '{ print $2, $2 - $4 + 1 }' ../data/tables/k8.txt > chains/k8/minimum.txt; echo "23 1" >> chains/k8/minimum.txt; ./compare.sh 23 | grep k=8; report "conflicting duplicate line" "${PIPESTATUS[0]}"
echo "== chain"
TOOLS="$tools" ./build.sh; report "build" $?
python3 chain.py 5 17 short5 | cut -c1-40 | tail -5
python3 chain.py 7 12 short7 | cut -c1-14 | tr '\n' ';'; echo; ls short7 | grep -v tuples | tr '\n' ' '; echo
echo "== witnesses"
cd "$work"; : > empty.txt; sed 5d data/tables/k6.txt > gap.txt; sed '$d' data/tables/k6.txt > short.txt
for f in empty gap short; do python3 verify/witnesses.py $f.txt | tail -1; report $f "${PIPESTATUS[0]}"; done
python3 verify/witnesses.py; report "no arguments" $?
echo "== search"
g++ -O3 -march=native -std=c++20 -pthread -Wall -Wextra -o search_g search/search.cpp; report build $?
head -12 data/tables/k6.txt > whole.txt; ./search_g 6 13 1 whole.txt | tail -1; report "resume, whole file" "${PIPESTATUS[0]}"
head -12 data/tables/k6.txt | head -c -1 > unended.txt; ./search_g 6 13 1 unended.txt; report "last line without newline" $?
head -12 data/tables/k6.txt | head -c -20 > cut.txt; ./search_g 6 13 1 cut.txt; report "cut line" $?
awk 'NR == 7 { $3 = $3 - 1 } { print }' data/tables/k6.txt | head -12 > wrong.txt; ./search_g 6 13 1 wrong.txt; report "size does not match witness" $?
