#!/bin/bash
cd "$(dirname "$0")/.." || exit 1
python3 src/split.py 17 3 71 --workers 1 --degrees 10 --bound --hybrid --counter-at-most --exact-y --noproof --stop-on-sat --tag mustsat_n17_k3_m71_d10 > logs/mustsat_n17_k3_m71_d10.out 2>&1 < /dev/null
for n in 9 10; do
  for k in 2 3; do
    echo "n=$n $(nauty-geng -q $n | bin/filtergraphs $k 1 | python3 src/lemma_check.py $k)" >> logs/lemma_check.log
  done
done
src/anneal_runs.sh src/anneal_specs.txt
