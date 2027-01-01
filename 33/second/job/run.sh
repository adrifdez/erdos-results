#!/bin/bash
set -u
cd "$(dirname "$0")"
job=$(pwd)
threads=${THREADS:-8}
cachebits=${CACHEBITS:-26}
split=${SPLIT:-10}
targets=${TARGETS:-"28:259 29:281 30:294 31:318"}
out=$job/out
mkdir -p "$out" "$job/bin"
log() {
    echo "$(date -u +%FT%TZ) $*" | tee -a "$out/run.log"
}

log "start threads=$threads cachebits=$cachebits split=$split targets=$targets"
g++ -O3 -march=native -std=c++17 -pthread -o bin/sq2 sq2.cpp || { log "compile sq2 failed"; exit 1; }
gcc -O2 -o bin/brute brute.c || { log "compile brute failed"; exit 1; }
g++ -O2 -std=c++17 -pthread -DSQ2_SOURCE="\"$job/sq2.cpp\"" -o bin/unit_test unit_test.cpp || { log "compile unit test failed"; exit 1; }

bin/unit_test > "$out/control_unit.txt" 2>&1 || { log "unit test FAILED"; exit 1; }

bash brute_control.sh bin/sq2 bin/brute 30 "$out/control_brute.txt" > "$out/control_brute.out" 2>&1 \
    || { log "brute-force control FAILED"; exit 1; }
bash witness_control.sh bin/sq2 check.py witnesses.txt "$out/control_witnesses.txt" > "$out/control_witnesses.out" 2>&1 \
    || { log "witness control FAILED"; exit 1; }
SPLIT=8 CACHEBITS=20 bash known_control.sh bin/sq2 summary.py known_values.txt 1 21 "$threads" "$out/control_work" \
    "$out/control_known.txt" > "$out/control_known.out" 2>&1 || { log "known-values control FAILED"; exit 1; }
rm -rf "$out/control_work"
log "controls passed"

for target in $targets; do
    k=${target%%:*}
    n=${target##*:}
    dir=$out/k${k}_n${n}
    if [ -f "$out/summary_k$k.txt" ] && grep -Eq "^RESULT k=$k N=$n (INFEASIBLE|COVERS)" "$out/summary_k$k.txt"; then
        log "k=$k N=$n already decided: $(grep '^RESULT' "$out/summary_k$k.txt")"
        continue
    fi
    log "k=$k N=$n running"
    bin/sq2 run "$k" "$n" "$threads" "$split" "$dir" cachebits="$cachebits" >> "$out/sq2_k$k.txt" 2>> "$out/sq2_k$k.log"
    status=$?
    python3 summary.py "$dir" "$k" "$n" "$split" > "$out/summary_k$k.txt"
    log "k=$k N=$n sq2 exit=$status $(grep '^RESULT' "$out/summary_k$k.txt")"
    if ! grep -Eq "^RESULT k=$k N=$n (INFEASIBLE|COVERS)" "$out/summary_k$k.txt"; then
        log "k=$k incomplete; rerun run.sh to resume"
        exit 1
    fi
done

: > "$out/summary.txt"
for target in $targets; do
    k=${target%%:*}
    grep '^RESULT' "$out/summary_k$k.txt" >> "$out/summary.txt"
done
log "done"
cat "$out/summary.txt"
