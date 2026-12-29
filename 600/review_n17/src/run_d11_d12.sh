#!/bin/bash
cd "$(dirname "$0")/.." || exit 1
workers=${WORKERS:-1}
python3 src/split.py 17 3 72 --workers "$workers" --degrees 12 --bound --hybrid --counter-at-most --exact-y --tag p12_n17_k3_m72 > logs/p12_n17_k3_m72.out 2>&1 < /dev/null
python3 src/split.py 17 3 72 --workers "$workers" --degrees 11 --bound --hybrid --counter-at-most --exact-y --tag p11_n17_k3_m72 > logs/p11_n17_k3_m72.out 2>&1 < /dev/null
