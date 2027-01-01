#!/bin/bash
set -u
cd "$(dirname "$0")"
THREADS=${THREADS:-20}
CORES=${CORES:-8-27}
mkdir -p bin out
gcc -O3 -march=native -o bin/dfs1189 src/dfs1189.c || exit 1
if [ ! -f out/controls_done ]; then
  taskset -c "$CORES" nice -n 19 python3 -I src/brute1189.py bin/dfs1189 2000 11 > out/brute_main.txt
  DFS_BINARY=bin/dfs1189 taskset -c "$CORES" python3 -I src/irreducible1189.py controls_sets.txt out/controls 4 > out/controls.log
  touch out/controls_done
fi
echo CONTROLS_DONE
DFS_BINARY=bin/dfs1189 taskset -c "$CORES" python3 -I src/irreducible1189.py candidates_y84.txt out/y84 "$THREADS" > out/y84.log
echo RUN_DONE
