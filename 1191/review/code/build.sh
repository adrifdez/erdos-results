#!/bin/sh
set -e
cd "$(dirname "$0")"
gcc -O3 -march=native -Wall -Wextra -o gs gsearch.c
for m in 1 2 3 4 5 6; do
  gcc -O3 -march=native -Wall -Wextra -DMUT=$m -o gs_m$m gsearch.c
done
