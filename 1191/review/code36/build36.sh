#!/bin/sh
set -e
cd "$(dirname "$0")"
gcc -O3 -march=native -Wall -Wextra -o gs36 gsearch.c
gcc -O3 -march=native -Wall -Wextra -DMUT=7 -o gs36_m7 gsearch.c
gcc -O3 -march=native -Wall -Wextra -o simple36 simple.c
