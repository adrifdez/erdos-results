#!/bin/bash
set -u
cd "$(dirname "$0")"
THREADS=${THREADS:-28}
START=${START:-27}
END=${END:-80}
mkdir -p results logs checkpoints
if [ ! -x f352b ] || [ f352b.cpp -nt f352b ]; then
    g++ -O2 -march=native -std=c++17 -o f352b f352b.cpp -lpthread || exit 1
fi
for N in $(seq "$START" "$END"); do
    if [ -s "results/$N.txt" ]; then
        continue
    fi
    if ! ./f352b "$N" --threads "$THREADS" --checkpoint "checkpoints/$N.ck" > "results/$N.tmp" 2> "logs/$N.log"; then
        echo "N=$N failed, see logs/$N.log"
        exit 1
    fi
    if ! python3 -I check.py "results/$N.tmp" > "logs/$N.check"; then
        echo "N=$N witness rejected by check.py"
        exit 1
    fi
    mv "results/$N.tmp" "results/$N.txt"
    cat results/[0-9]*.txt | sort -n > table.tmp && mv table.tmp table.txt
    cat logs/[0-9]*.log | grep '^N=' | sort -t= -k2 -n > timing.tmp && mv timing.tmp timing.txt
done
