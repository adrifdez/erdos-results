#!/usr/bin/env bash
set -u
cd "$(dirname "$0")"
export OMP_NUM_THREADS="${THREADS:-8}"
mkdir -p logs repro
status=0
check() {
  local name=$1 expected=$2 directory=$3
  local worst
  worst=$(sort -k2,2n "$directory/summary.txt" | tail -1 | cut -d' ' -f2)
  if [ "$worst" = "$expected" ]; then
    echo "PASS $name: worst class $worst, as published or as the scout found"
  else
    echo "FAIL $name: worst class $worst, expected $expected"
    status=1
  fi
}
while read -r n q p s expected; do
  name="n${n}_q${q}_p${p}_s${s}"
  directory="repro/$name"
  if [ ! -f "$directory/summary.txt" ]; then
    bin/dissect "$n" "$q" "$p" "$s" "$directory" > "logs/repro_$name.log" 2>&1 || status=1
    rm -f "$directory/state.bin"
  fi
  check "$name" "$expected" "$directory"
  bin/verify "$n" "$directory" > "logs/repro_${name}_verify.log" 2>&1 || status=1
  bin/cells "$n" "$directory" > "logs/repro_${name}_cells.log" 2>&1 || status=1
  python3 cellgrid.py "$n" "$directory" 3e7 > "logs/repro_${name}_cellgrid.log" 2>&1 || status=1
  echo "  verify:   $(tail -1 "logs/repro_${name}_verify.log")"
  echo "  cells:    $(tail -1 "logs/repro_${name}_cells.log")"
  echo "  cellgrid: $(tail -1 "logs/repro_${name}_cellgrid.log")"
done <<'LIST'
4 12 0 0 733
4 12 12 0 703
5 9 0 0 1921
5 8 8 0 1921
5 9 9 0 1773
6 16 0 0 216149
LIST
for table in n5_q9_p9 n6_q16_p0; do
  if diff <(cut -d' ' -f1,2 "repro/${table}_s0/summary.txt") "scout_minima_$table.txt" > /dev/null; then
    echo "PASS $table: every class minimum equals the scout's"
  else
    echo "FAIL $table: class minima differ from the scout's"
    status=1
  fi
done
exit "$status"
