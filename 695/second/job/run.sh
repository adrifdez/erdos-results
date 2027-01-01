#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
threads=${THREADS:-8}
phase_a_limit=${PHASE_A_LIMIT:-200000000000}
chain_length=23
bound=2957807053316399
mkdir -p bin out work
if [ ! -x bin/levelsearch ] || [ src/levelsearch.cpp -nt bin/levelsearch ]; then
  g++ -O3 -march=native -fopenmp -std=c++20 -o bin/levelsearch src/levelsearch.cpp
fi
echo "start $(date -u +%FT%TZ) threads $threads phase_a_limit $phase_a_limit" >> out/log.txt
status=0
/usr/bin/time -v -a -o out/resources.txt nice -n 19 ./bin/levelsearch "$chain_length" "$bound" \
  --threads "$threads" --phase-a-limit "$phase_a_limit" --work work \
  --summary out/summary.txt --top-lists out/top_levels.txt 2>> out/log.txt || status=$?
echo "levelsearch exit status $status" >> out/log.txt
[ -f out/summary.txt ] || exit "$status"
cp work/levels.txt out/levels.txt
cp work/timing.txt out/timing.txt
python3 tools/chain_check.py --from-summary out/summary.txt --expect-length "$chain_length" \
  --certificate-out out/pratt_certificate.txt --label "M_$chain_length witness chain" > out/chain_check.txt || true
if command -v gp > /dev/null; then
  chain=$(grep '^chain ' out/summary.txt | cut -d: -f2 | xargs | tr ' ' ',')
  if [ -n "$chain" ]; then
    echo "v=[$chain]; print(\"pari isprime all: \", vecmin(vector(#v, i, isprime(v[i])))); print(\"pari congruences all: \", vecmin(vector(#v - 1, i, (v[i + 1] - 1) % v[i] == 0)))" |
      gp -q > out/pari_check.txt
  fi
fi
echo "done $(date -u +%FT%TZ)" >> out/log.txt
cat out/summary.txt
exit "$status"
