#!/bin/bash
set -u
BIN=${BIN:-./search}
THREADS=${THREADS:-4}
OUT=${OUT:-controls}
TS=${TS-taskset -c 0-7 nice -n 10}
mkdir -p "$OUT"
SUMMARY="$OUT/summary.txt"
: > "$SUMMARY"

say() { echo "$*" | tee -a "$SUMMARY"; }

run() {
    local name=$1
    shift
    rm -rf "$OUT/$name"
    $TS "$BIN" "$@" > "$OUT/$name.log" 2>&1
    echo "exit $?" >> "$OUT/$name.log"
}

kept_at() { awk -v m="$2" '$1 == m && $2 ~ /^[0-9]+$/ { print $2 }' "$OUT/$1.log" | tail -1; }
table() { grep -E '^ +[0-9]+ +[0-9]+ ' "$OUT/$1.log" | awk '{ print $1, $2, $3, $4, $5 }'; }
hist() { awk -v m="$2" '/^histogram of conv at size/ { on = ($6 == m) } on && /^  conv/ { printf "%s:%s ", $2, $4 }' "$OUT/$1.log"; }

check() {
    if [ "$2" = "$3" ]; then say "PASS  $1: got [$2]"; else say "FAIL  $1: got [$2], expected [$3]"; fi
}

run all9 9 none "$THREADS" "$OUT/all9"
got=$(for m in 4 5 6 7 8 9; do kept_at all9 $m; done | tr '\n' ' ' | sed 's/ $//')
check "unrestricted counts n=4..9" "$got" "2 3 16 135 3315 158830"

run all9_scalar 9 none "$THREADS" "$OUT/all9_scalar" none scalar
check "scalar and bitmask checks give the same table (n=9, no threshold)" "$(table all9_scalar | md5sum)" "$(table all9 | md5sum)"

run all9_lemma 9 none "$THREADS" "$OUT/all9_lemma" none checklemma
check "sector lemma holds at every leaf (n=9, no threshold)" "$(grep -c '^fatal' "$OUT/all9_lemma.log") $(kept_at all9_lemma 9)" "0 158830"

for spec in "10 244 0" "10 245 +" "11 349 0" "11 350 +"; do
    set -- $spec
    run n$1_t$2 $1 $2 "$THREADS" "$OUT/n$1_t$2"
    k=$(kept_at n$1_t$2 $1)
    if [ "$3" = "0" ]; then check "N=$1 T=$2 leaves nothing" "$k" "0"; else
        if [ "${k:-0}" -gt 0 ]; then say "PASS  N=$1 T=$2 leaves something: $k classes, conv histogram $(hist n$1_t$2 $1)"; else say "FAIL  N=$1 T=$2 leaves nothing"; fi
    fi
done

run n12_t486 12 486 "$THREADS" "$OUT/n12_t486"
check "N=12 T=486 survivors (conv histogram at size 12)" "$(hist n12_t486 12)" "486:6 "

run n12_t486_scalar 12 486 "$THREADS" "$OUT/n12_t486_scalar" none scalar
check "scalar and bitmask checks give the same table (N=12, T=486)" "$(table n12_t486_scalar | md5sum)" "$(table n12_t486 | md5sum)"

kept_ext() { grep -E '^ +[0-9]+ +[0-9]+ ' "$OUT/$1.log" | awk '{ print $1, $2, $4, $5 }'; }
for spec in "12 486" "13 662"; do
    set -- $spec
    [ -f "$OUT/n$1_t$2.log" ] || run n$1_t$2 $1 $2 "$THREADS" "$OUT/n$1_t$2"
    run n$1_t$2_nolook $1 $2 "$THREADS" "$OUT/n$1_t$2_nolook" none nolookahead
    check "lookahead on/off give the same kept classes, extensions and passed counts (N=$1, T=$2)" "$(kept_ext n$1_t$2 | md5sum)" "$(kept_ext n$1_t$2_nolook | md5sum)"
    if [ "$1" = 13 ]; then
        run n13_t662_lemma 13 662 "$THREADS" "$OUT/n13_t662_lemma" none checklemma
        check "sector lemma holds at every leaf (N=13, T=662)" "$(grep -c '^fatal' "$OUT/n13_t662_lemma.log")" "0"
        say "INFO  N=13 T=662 conv histogram at size 13: $(hist n13_t662 13)"
    fi
done

run n14_t886 14 886 "$THREADS" "$OUT/n14_t886"
check "N=14 T=886 conv histogram at size 14" "$(hist n14_t886 14)" "884:1 885:3 886:13 "

say "--- controls that must fail (each must change some control above) ---"
for spec in "weight 10 245" "weight 11 350" "weight 12 486" "threshold 10 245" "threshold 11 350" "threshold 12 486"; do
    set -- $spec
    name=break_$1_n$2_t$3
    run $name $2 $3 "$THREADS" "$OUT/$name" $1
    good=$(hist n$2_t$3 $2)
    bad=$(hist $name $2)
    if [ "$good" != "$bad" ]; then say "PASS  broken $1 changes N=$2 T=$3: [$good] -> [$bad]"; else say "same  broken $1 leaves N=$2 T=$3 unchanged: [$bad]"; fi
done
for mode in extension extension-first-pair extension-last-pair relations; do
    name=break_${mode}_all9
    run $name 9 none "$THREADS" "$OUT/$name" $mode
    got=$(for m in 4 5 6 7 8 9; do kept_at $name $m; done | tr '\n' ' ' | sed 's/ $//')
    fatal=$(grep -h '^fatal' "$OUT/$name.log" | head -1)
    if [ "$got" != "2 3 16 135 3315 158830" ] || [ -n "$fatal" ]; then say "PASS  broken $mode changes the unrestricted counts: [$got] ${fatal}"; else say "same  broken $mode leaves the unrestricted counts unchanged"; fi
    name=break_${mode}_n10_t245
    run $name 10 245 "$THREADS" "$OUT/$name" $mode
    bad=$(hist $name 10)
    good=$(hist n10_t245 10)
    fatal=$(grep -h '^fatal' "$OUT/$name.log" | head -1)
    if [ "$good" != "$bad" ] || [ -n "$fatal" ]; then say "PASS  broken $mode changes N=10 T=245: [$good] -> [$bad] ${fatal}"; else say "same  broken $mode leaves N=10 T=245 unchanged: [$bad]"; fi
done

say "--- recount script against the search's own count ---"
$TS python3 recount_test.py "$BIN" "$OUT/recount_sets" 838 30 > "$OUT/recount_test.log" 2>&1
say "$(tail -2 "$OUT/recount_test.log" | tr '\n' ' ') (exit $?)"

say "--- canon.py on the program's lists ---"
$TS python3 canon_test.py "$OUT"/all9/kept_8.txt "$OUT"/all9/kept_9.txt "$OUT"/n11_t350/kept_10.txt "$OUT"/n11_t350/kept_11.txt "$OUT"/n12_t486/kept_11.txt "$OUT"/n12_t486/kept_12.txt > "$OUT/canon_test.log" 2>&1
say "$(cat "$OUT/canon_test.log")"
