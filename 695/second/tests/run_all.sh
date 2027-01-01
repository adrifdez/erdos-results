#!/usr/bin/env bash
set -uo pipefail
cd "$(dirname "$0")/.."
mkdir -p bin tests/out
g++ -O3 -march=native -fopenmp -std=c++20 -Wall -Wextra -o bin/levelsearch src/levelsearch.cpp
python3 tools/brute_heights.py --limit 10000000 --out-dir tests/out/brute \
  --query 14 10000000 --query 12 10000000 --query 10 10000000 --query 9 9999991 --query 16 10000000 \
  --query 11 5000011 --query 8 1000000 --query 13 7777777 --query 20 10000000 --query 6 100000 \
  > tests/out/brute_heights.txt
bash tests/small_controls.sh bin/levelsearch tests/out/small > tests/out/small_controls.txt 2>&1
bash tests/published_controls.sh bin/levelsearch tests/out/published > tests/out/published_controls.txt 2>&1
bash tests/resume_control.sh bin/levelsearch tests/out/resume > tests/out/resume_control.txt 2>&1
bash tests/phase_a_limits.sh bin/levelsearch tests/out/published/summary_H21_backlands.txt tests/out/phase_a_limits \
  > tests/out/phase_a_limits.txt 2>&1
bash tests/broken_variants.sh tests/out/broken > tests/out/broken_variants.txt 2>&1
bash tests/scaling_runs.sh bin/levelsearch tests/out/scaling > tests/out/scaling_runs.txt 2>&1
grep -h -E "failures|caught|^FAIL" tests/out/small_controls.txt tests/out/published_controls.txt \
  tests/out/resume_control.txt tests/out/phase_a_limits.txt tests/out/broken_variants.txt
