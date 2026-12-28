#!/usr/bin/env bash
set -euo pipefail
threads="$1"
bash shrink_all.sh m18_all.g6 4 6 g18.g6 "$threads"
./finish g18.g6 4 4 7 "$threads" > g22a4.g6
wc -l g22a4.g6
