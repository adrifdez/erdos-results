#!/bin/bash
cd "$(dirname "$0")/.." || exit 1
flags="--bound --hybrid --counter-at-most --exact-y"
python3 src/split.py 16 2 58 --workers 1 $flags --tag c2_n16_k2_m58 > logs/c2_n16_k2_m58.out 2>&1 < /dev/null
python3 src/split.py 16 2 57 --workers 1 $flags --noproof --stop-on-sat --tag c2sat_n16_k2_m57 > logs/c2sat_n16_k2_m57.out 2>&1 < /dev/null
python3 src/split.py 16 3 64 --workers 1 $flags --noproof --stop-on-sat --tag c2sat_n16_k3_m64 > logs/c2sat_n16_k3_m64.out 2>&1 < /dev/null
