#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
g++ -O3 -march=native -std=c++17 -Wall -Wextra -o build/s388 src/s388.cpp -lgmp -lpthread
gcc -O2 -Wall -o build/direct src/direct.c -lpthread
for flag in BROKEN_WINDOW_STRICT BROKEN_NO_CORRECTION BROKEN_LO_PLUS_ONE BROKEN_TRUNC128 BROKEN_PHASE BROKEN_ZERO; do
  g++ -O3 -march=native -std=c++17 -D$flag -o build/s388_$flag src/s388.cpp -lgmp -lpthread 2>/dev/null
done
ls build
