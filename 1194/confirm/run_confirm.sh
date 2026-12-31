#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
cp ../controls/check_ruler.py .
cp ../data/ladder_state.jsonl .
gcc -O3 -march=native -Wall -Wextra -o ruler2 ../second/ruler2.c
export WORKERS=24
export PARTS=2048
export SPLIT_LEVEL=4
python3 -I confirm1194.py
echo "confirm finished $(date -u +%FT%TZ)"
