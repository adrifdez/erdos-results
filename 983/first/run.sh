#!/bin/bash
set -u
cd "$(dirname "$0")" || exit 1
export WORKERS=${WORKERS:-6}
export NMIN=${NMIN:-2}
export NMAX=${NMAX:-140}
export CADICAL_DIR=${CADICAL_DIR:?set CADICAL_DIR to a built CaDiCaL source tree}
export DRAT_TRIM=${DRAT_TRIM:-drat-trim}
mkdir -p bin out check logs work
if [ ! -x bin/solver ] || [ solver.cpp -nt bin/solver ]; then
  g++ -O2 -std=c++20 -I"$CADICAL_DIR/src" solver.cpp "$CADICAL_DIR/build/libcadical.a" -o bin/solver.tmp || exit 1
  mv bin/solver.tmp bin/solver
fi
seq "$NMAX" -1 "$NMIN" | xargs -P "$WORKERS" -n 1 ./row.sh
python3 -I compare983.py out --balsa data/balsa/table983.csv --oeis data/oeis/b400042.txt --check-dir check --f-table logs/f_table.txt > logs/compare.tmp && mv logs/compare.tmp logs/compare.txt
grep -h -E '^(PASS|FAIL)' check/*.txt | awk '{ print $1 }' | sort | uniq -c > logs/check_summary.txt
cat logs/check_summary.txt
