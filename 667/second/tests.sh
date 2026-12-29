#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
WITH_N8=${WITH_N8:-0}
JOBS=${JOBS:-8}
if [ ! -x gen667 ] || [ gen667.c -nt gen667 ] || [ nautymin.h -nt gen667 ]; then
    gcc -O3 -march=native -Wall -o gen667 gen667.c -l:libnautyL1-2.8.8.so
fi
[ -x brute ] && [ brute -nt brute.c ] || gcc -O3 -march=native -Wall -o brute brute.c
G=$PWD/gen667
B=$PWD/brute
T=$PWD/testwork
rm -rf "$T"
mkdir -p "$T/tmp"
export TMPDIR=$T/tmp
fail=0
report() { echo "$*" | tee -a "$T/summary.txt"; }

for spec in "1/10" "1/2" "9/10"; do
    for n in 1 2 5 10 20 33 40 62 63 64; do nauty-genrang -g -q -P$spec -S$((n * 7 + ${#spec})) "$n" 200; done
done >"$T/rand.g6"
"$G" canon "$T/rand.g6" "$T/mine.g6"
nauty-labelg -q "$T/rand.g6" "$T/labelg.g6"
nauty-ranlabg -q "$T/rand.g6" "$T/perm.g6"
"$G" canon "$T/perm.g6" "$T/mine2.g6"
if cmp -s "$T/mine.g6" "$T/labelg.g6" && cmp -s "$T/mine.g6" "$T/mine2.g6"; then
    report "ok canonical forms equal nauty-labelg and are invariant under relabelling ($(wc -l <"$T/rand.g6") graphs)"
else
    report "FAIL canonical forms"
    fail=1
fi

head -n 1200 "$T/rand.g6" | awk 'length($0) < 40' >"$T/small.g6"
for k in 2 3 4 5; do
    if "$G" clique "$k" "$T/small.g6" >/dev/null; then report "ok clique search k=$k agrees with brute force"; else
        report "FAIL clique search k=$k"
        fail=1
    fi
done
for spec in "6 0" "6 3" "6 8" "4 1" "5 6"; do
    if "$G" listcount $spec "$T/small.g6" >/dev/null; then report "ok sparse-set listing k,theta=$spec agrees with brute force"; else
        report "FAIL sparse-set listing $spec"
        fail=1
    fi
done

expect() {
    local label=$1 want=$2 got=$3
    if [ "$want" = "$got" ]; then report "ok $label: $got"; else
        report "FAIL $label: want $want got $got"
        fail=1
    fi
}
for mode in s a S A; do
    expect "all graphs n<=9 mode $mode" "1 2 4 11 34 156 1044 12346 274668" "$(./cell.sh "$G" 3 0 20 $mode 9 "$T/all$mode" "$JOBS")"
    expect "triangle-free n<=11 mode $mode" "1 2 3 7 14 38 107 410 1897 12172 105071" "$(./cell.sh "$G" 3 0 2 $mode 11 "$T/tf$mode" "$JOBS")"
done
geng_counts=""
for n in $(seq 1 10); do geng_counts="$geng_counts $(nauty-geng -k -u $n 2>&1 | awk '/graphs generated/ {print $2}')"; done
for mode in s a; do
    expect "K4-free n<=10 mode $mode (nauty-geng -k)" "${geng_counts# }" "$(./cell.sh "$G" 3 0 3 $mode 10 "$T/k4$mode" "$JOBS")"
done
for mode in s a; do
    expect "R(3,4)=9 with (3,4)-graph counts, mode $mode" "1 2 3 6 9 15 9 3 0" "$(./cell.sh "$G" 4 1 2 $mode 20 "$T/r34$mode" "$JOBS")"
    expect "R(5,3)=14 with (3,5)-graph counts, mode $mode" "1 2 3 7 13 32 71 179 290 313 105 12 1 0" "$(./cell.sh "$G" 5 1 2 $mode 20 "$T/r35$mode" "$JOBS")"
    got=$(./cell.sh "$G" 5 2 2 $mode 20 "$T/r5e$mode" "$JOBS")
    expect "R(K5-e,K3)=11 (first empty level), mode $mode" 11 "$(echo "$got" | wc -w)"
    got=$(./cell.sh "$G" 6 2 2 $mode 30 "$T/r6e$mode" "$JOBS")
    expect "R(K6-e,K3)=17 (first empty level), mode $mode" 17 "$(echo "$got" | wc -w)"
    for m in 2 3 4; do
        got=$(./cell.sh "$G" 4 3 $m $mode 30 "$T/p43m$m$mode" "$JOBS")
        expect "N_{4,3}($m)=3m+1, mode $mode" $((3 * m + 1)) "$(echo "$got" | wc -w)"
    done
done

for p in 3 4 5 6 7; do
    for ((q = 0; q <= (p - 1) * (p - 2) / 2 + 1; q++)); do
        for m in 2 3 4; do for mode in s a; do echo "$p $q $m $mode"; done; done
    done
done >"$T/grid7.txt"
if xargs -P "$JOBS" -L 1 sh -c "./brutecheck.sh $G $B \$0 \$1 \$2 7 \$3" <"$T/grid7.txt" >"$T/brute7.txt" 2>&1; then
    report "ok brute force over all labelled graphs, n<=7: $(grep -c '^ok' "$T/brute7.txt") of $(wc -l <"$T/grid7.txt") (p,q,m,mode) combinations"
else
    report "FAIL brute force n<=7: $(grep -v '^ok' "$T/brute7.txt" | head -3)"
    fail=1
fi
if [ "$WITH_N8" -eq 1 ]; then
    for c in "4 2 3" "4 3 2" "4 4 3" "5 3 2" "5 3 3" "5 4 2" "5 5 3" "5 6 2" "5 7 3" "5 7 4" "6 3 2" "6 4 3" \
        "6 6 2" "6 8 3" "6 10 2" "6 11 3" "6 11 4" "7 3 2" "7 5 3" "7 8 2" "7 11 3" "7 14 2" "7 16 3" "7 16 4"; do
        for mode in s a; do echo "$c $mode"; done
    done >"$T/grid8.txt"
    if xargs -P "$JOBS" -L 1 sh -c "./brutecheck.sh $G $B \$0 \$1 \$2 8 \$3" <"$T/grid8.txt" >"$T/brute8.txt" 2>&1; then
        report "ok brute force over all labelled graphs, n<=8: $(grep -c '^ok' "$T/brute8.txt") of $(wc -l <"$T/grid8.txt") combinations"
    else
        report "FAIL brute force n<=8: $(grep -v '^ok' "$T/brute8.txt" | head -3)"
        fail=1
    fi
fi

for c in "5 3 3" "5 4 4" "5 5 4" "6 5 3" "6 6 3" "6 7 3" "7 9 3" "7 10 3" "6 11 5" "7 16 5"; do
    read -r p q m <<<"$c"
    s=$(./cell.sh "$G" $p $q $m s 64 "$T/x$p.$q.$m.s" "$JOBS")
    a=$(./cell.sh "$G" $p $q $m a 64 "$T/x$p.$q.$m.a" "$JOBS")
    same=1
    for f in "$T/x$p.$q.$m.s"/*.g6; do
        cmp -s <(sort "$f") <(sort "$T/x$p.$q.$m.a/$(basename "$f")") || same=0
    done
    if [ "$s" = "$a" ] && [ "$same" -eq 1 ]; then report "ok modes s and a give identical classes for p=$p q=$q m=$m: $s"; else
        report "FAIL modes differ for p=$p q=$q m=$m"
        fail=1
    fi
done
for c in "5 3 3" "6 6 3" "7 16 5"; do
    read -r p q m <<<"$c"
    s=$(./cell.sh "$G" $p $q $m s 64 "$T/y$p.$q.$m.s" "$JOBS")
    all=$(./cell.sh "$G" $p $q $m S 64 "$T/y$p.$q.$m.S" "$JOBS")
    expect "canonical augmentation equals all-children dedup by sort -u for p=$p q=$q m=$m" "$all" "$s"
done

if python3 check.py --self-test 3000 >"$T/selftest.txt"; then report "ok $(cat "$T/selftest.txt")"; else
    report "FAIL check.py self-test"
    fail=1
fi
rm -rf "$T/tmp"
[ "$fail" -eq 0 ] && report "ALL TESTS PASSED" || report "SOME TESTS FAILED"
exit "$fail"
