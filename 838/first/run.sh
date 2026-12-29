#!/usr/bin/env bash
set -uo pipefail
cd "$(dirname "$0")"
[ -x chain_search ] || g++ -O3 -march=native -std=c++17 -pthread -o chain_search chain_search.cpp || exit 1
sha256sum chain_search.cpp > provenance.txt
for T in 1166 1167; do
  [ -s "done.$T" ] && continue
  /usr/bin/time -f "%e s %U user %M KB" ./chain_search 15 "$T" 7 "out$T" > "run$T.log" 2>&1
  echo $? > "done.$T"
done
