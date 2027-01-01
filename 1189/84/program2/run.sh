#!/bin/bash
set -u
cd "$(dirname "$0")"
g++ -O3 -march=native -std=c++17 -o cover cover.cpp || exit 1
JOBS=${JOBS:-8} BASE_MAX=84 TIME_LIMIT=0 OUT_DIR=${OUT_DIR:-out} SEARCH_OPTIONS="--prefix 13 --cache-max 2000000" python3 -u driver.py candidates.txt
