#!/bin/bash
set -u
sq2=$1
summary=$2
known=$3
kmin=$4
kmax=$5
threads=$6
work=$7
log=$8
split=${SPLIT:-10}
cachebits=${CACHEBITS:-24}
mkdir -p "$work"
failures=0
: > "$log"
for k in $(seq "$kmin" "$kmax"); do
    a=$(awk -v k="$k" '$1 == k {print $2}' "$known")
    if [ -z "$a" ]; then
        echo "k=$k missing from $known" | tee -a "$log"
        failures=$((failures + 1))
        continue
    fi
    for n in "$a" $((a + 1)); do
        dir="$work/k${k}_n${n}"
        rm -rf "$dir"
        start=$(date +%s.%N)
        "$sq2" run "$k" "$n" "$threads" "$split" "$dir" cachebits="$cachebits" > "$dir.run" 2> "$dir.err"
        status=$?
        end=$(date +%s.%N)
        own=$(grep '^RESULT' "$dir.run")
        sum=$(python3 "$summary" "$dir" "$k" "$n" "$split" | grep '^RESULT')
        secs=$(awk -v s="$start" -v e="$end" 'BEGIN {printf "%.1f", e - s}')
        if [ "$n" -eq "$a" ]; then want=COVERS; else want=INFEASIBLE; fi
        verdict=ok
        case "$sum" in
            *" $want"*) ;;
            *) verdict=FAIL ;;
        esac
        case "$own" in
            *" $want"*) ;;
            *) verdict=FAIL ;;
        esac
        [ "$status" -eq 0 ] || verdict=FAIL
        [ "$verdict" = ok ] || failures=$((failures + 1))
        echo "k=$k N=$n want=$want $verdict time=${secs}s | sq2: $own | summary: $sum" | tee -a "$log"
        rm -rf "$dir"
    done
done
echo "failures=$failures" | tee -a "$log"
[ "$failures" -eq 0 ] && echo "KNOWN CONTROL PASSED k=$kmin..$kmax" || { echo "KNOWN CONTROL FAILED"; exit 1; }
