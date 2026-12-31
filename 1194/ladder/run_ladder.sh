#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
cp ../controls/check_ruler.py .
gcc -O3 -march=native -Wall -Wextra -o ruler1 ../first/ruler1.c
export SEED_N=71
export SEED_R=99/8
export SEED_MARKS=0,2,8,9,13,29,32,47,57,69,83,100,135,197,230,276,341,383,446,487,545,595,654,727,791
export WORKERS="${WORKERS:-20}"
export PIECES="${PIECES:-2048}"
export SPLIT_DEPTH="${SPLIT_DEPTH:-4}"
export CANDIDATES="${CANDIDATES:-3}"
export FINAL_N="${FINAL_N:-79}"
export HOURS="${HOURS:-4}"
python3 -I ladder1194.py
echo "ladder finished $(date -u +%FT%TZ)"
