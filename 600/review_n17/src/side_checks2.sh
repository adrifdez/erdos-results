#!/bin/bash
cd "$(dirname "$0")/.." || exit 1
run_lemma() {
  local n=$1 k=$2 min_edges=$3
  echo "n=$n k=$k min_edges=$min_edges $(nauty-geng -q "$n" | bin/filtergraphs "$k" "$min_edges" | python3 src/lemma_check.py "$k")" >> logs/lemma_check.log
}
run_lemma 9 2 1
run_lemma 9 3 1
run_lemma 10 2 1
run_lemma 10 3 27
src/anneal_runs.sh src/anneal_specs.txt
