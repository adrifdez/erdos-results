#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export THREADS="${THREADS:-8}"
k="${K:-52}"
x1="${X1_SMALL:-300000000000000}"
sieve_chunk="${SIEVE_CHUNK:-274877906944}"
ell_chunk="${ELL_CHUNK:-4294967296}"
out="${OUT_DIR:-out}"
mkdir -p "$out"

log() {
    echo "$(date -u +%Y-%m-%dT%H:%M:%SZ) $*" | tee -a "$out/run.log"
}

if [ ! -x search ] || [ search.cpp -nt search ]; then
    g++ -O2 -std=c++17 -mavx2 -mfma -mbmi -mpopcnt -ffp-contract=off -Wall -Wextra -o search search.cpp -lgmpxx -lgmp
fi
log "start k=$k x1=$x1 threads=$THREADS"
sha256sum search.cpp runge.py summary.py run.sh | tee -a "$out/run.log"

python3 runge.py --k "$k" --x1 "$x1" --sieve-chunk "$sieve_chunk" --ell-chunk "$ell_chunk" \
    --out "$out/params.new" --proof "$out/proof.txt" | tee -a "$out/run.log"
if [ -f "$out/params.txt" ]; then
    if ! cmp -s "$out/params.txt" "$out/params.new"; then
        log "parameters differ from the ones of the existing run in $out; refusing to resume"
        exit 3
    fi
    rm -f "$out/params.new"
    log "resuming"
else
    mv "$out/params.new" "$out/params.txt"
fi

./search selfcheck "$out/params.txt" | tee -a "$out/run.log"
./search search "$out/params.txt" "$out/run" all 2>> "$out/search.log"
log "search finished"
python3 summary.py "$out/params.txt" "$out/run" "$out/summary.txt" | tee -a "$out/run.log"
log "done"
