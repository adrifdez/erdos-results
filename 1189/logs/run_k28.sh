#!/bin/bash
set -u
cd "$(dirname "$0")"
THREADS=${THREADS:-8}
mkdir -p bin out
gcc -O3 -march=native -o bin/dfs1189 src/dfs1189.c || exit 1
sed 's/int need = use_need ? uncovered - rest_best : 1;/int need = use_need ? uncovered - rest_best + 1 : 1;/' src/dfs1189.c > bin/mutant_need.c
sed 's/int prefix = a % prime_power\[k\]\[l\];/int prefix = a % prime_power[k][l + 1];/' src/dfs1189.c > bin/mutant_node.c
sed 's/for (int a = 0; a < m; a++) {/for (int a = 0; a < m - 1; a++) {/' src/dfs1189.c > bin/mutant_lastclass.c
for m in mutant_need mutant_node mutant_lastclass; do
  cmp -s src/dfs1189.c "bin/$m.c" && { echo "mutant $m unchanged"; exit 1; }
  gcc -O3 -march=native -o "bin/$m" "bin/$m.c" || exit 1
done
if [ ! -f out/controls_done ]; then
  python3 -I src/brute1189.py bin/dfs1189 4000 1 > out/brute_main.txt
  python3 -I src/brute1189.py bin/dfs1189 2000 2 -nosym > out/brute_nosym.txt
  python3 -I src/brute1189.py bin/dfs1189 2000 3 -noneed > out/brute_noneed.txt
  for m in mutant_need mutant_node mutant_lastclass; do
    python3 -I src/brute1189.py "bin/$m" 2000 4 > "out/brute_$m.txt"
  done
  DFS_BINARY=bin/dfs1189 python3 -I src/irreducible1189.py controls_sets.txt out/controls "$THREADS" > out/controls.log
  for m in mutant_need mutant_node mutant_lastclass; do
    DFS_BINARY="bin/$m" python3 -I src/irreducible1189.py controls_sets.txt "out/controls_$m" "$THREADS" > "out/controls_$m.log"
  done
  touch out/controls_done
fi
echo CONTROLS_DONE
DFS_BINARY=bin/dfs1189 python3 -I src/irreducible1189.py candidates_k28.txt out/k28 "$THREADS" > out/k28.log
echo RUN_DONE
