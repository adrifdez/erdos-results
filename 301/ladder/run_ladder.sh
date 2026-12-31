#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
cp ../second/{verify_pool.py,free_check.py,check_ladder.py} ../controls/{compare_public.py,oeis_values.txt,public_values.txt} .
gcc -O2 -march=native -pthread -o cegar301 ../first/cegar301.c -lgmp
gcc -O2 -march=native -o hs301 ../second/hs301.c
export FINAL_N="${FINAL_N:-129}" HOURS="${HOURS:-3}" PER_A=200 TOTAL_LIMIT=100000 PROOF=0
export ORACLE_THREADS="${ORACLE_THREADS:-7}"
python3 ladder301.py
python3 compare_public.py out/state.jsonl oeis_values.txt public_values.txt
HS_BINARY=./hs301 python3 check_ladder.py out 99
