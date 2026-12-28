#!/bin/bash
set -u
cd "$(dirname "$0")" || exit 1
CADICAL=${CADICAL:-cadical}
DRAT_TRIM=${DRAT_TRIM:-drat-trim}
THREADS=${THREADS:-8}
export CADICAL DRAT_TRIM
work=controls_work
rm -rf "$work"
mkdir -p "$work" bin
failures=0

verdict() {
  if [ "$1" -eq 0 ]; then echo "PASS $2"; else echo "FAIL $2"; failures=$((failures + 1)); fi
}

drat_verified() {
  tr -d '\r' < "$1" | grep -qx 's VERIFIED'
}

must_fail() {
  if [ "$1" -ne 0 ]; then echo "PASS $2"; else echo "FAIL $2"; failures=$((failures + 1)); fi
}

if [ ! -x bin/s840 ] || [ s840.c -nt bin/s840 ]; then
  gcc -O3 -march=native -Wall -Wextra -o bin/s840.tmp s840.c -lpthread && mv bin/s840.tmp bin/s840
fi

bin/s840 columns 10 "$work/ckpt" "$work/out" "$THREADS" 2> "$work/columns.log"
verdict $? "branch and bound computes columns k = 3..10"

python3 check_witness.py "$work/out" --validate --quiet > "$work/check_genuine.txt"
verdict $? "checker accepts the genuine columns and the published k = 10 values"

mutate() {
  local name=$1 diameter=$2 field=$3 value=$4
  mkdir -p "$work/$name"
  cp "$work"/out/k*.txt "$work/$name/"
  awk -v d="$diameter" -v f="$field" -v v="$value" '$1 == d { $f = v } { print }' "$work/out/k10.txt" > "$work/$name/k10.txt"
  if cmp -s "$work/out/k10.txt" "$work/$name/k10.txt"; then return 0; fi
  python3 check_witness.py "$work/$name" --k 10 --quiet > "$work/$name.txt"
}

mutate golomb_collision 55 5 2
must_fail $? "checker rejects k=10 D=55 witness with a_3 changed to 2"
mutate threshold_shift 39 6 9
must_fail $? "checker rejects k=10 D=39 witness with a_4 changed from 8 to 9"
mutate wrong_end 46 12 45
must_fail $? "checker rejects k=10 D=46 witness whose largest element is changed to 45"
mutate wrong_claim 50 2 55
must_fail $? "checker rejects k=10 D=50 row claiming g = 55"

witness_of() {
  awk -v d="$2" '$1 == d { s = $3; for (i = 4; i < NF; i++) s = s "," $i; print s }' "${3:-$work/out}/k$1.txt"
}

probe() {
  local k=$1 diameter=$2 loss=$3 expected_count=$4 checkpoints=${5:-$work/ckpt} outs=${6:-$work/out}
  local line count witness
  line=$(bin/s840 probe "$k" "$diameter" "$loss" "$checkpoints" "$THREADS")
  count=$(echo "$line" | sed -n 's/.*count=\([0-9]*\).*/\1/p')
  witness=$(echo "$line" | sed -n 's/.*witness=\([0-9,a-z]*\).*/\1/p')
  if [ "$expected_count" = 0 ]; then
    [ "$count" = 0 ] && [ "$witness" = none ]
  else
    [ "$count" = "$expected_count" ] && [ "$witness" = "$(witness_of "$k" "$diameter" "$outs")" ]
  fi
}

for spec in "39 52 2" "46 53 2" "50 54 2" "55 55 2"; do
  set -- $spec
  diameter=$1 g=$2 count=$3
  loss=$((55 - g))
  if [ "$loss" -gt 0 ]; then
    probe 10 "$diameter" $((loss - 1)) 0
    verdict $? "B&B finds nothing with |A+A| >= $((g + 1)) at k=10 D=$diameter"
  fi
  probe 10 "$diameter" "$loss" "$count"
  verdict $? "B&B finds $count sets with |A+A| >= $g at k=10 D=$diameter and the out-file witness"
done
probe 10 54 0 0
verdict $? "B&B finds no Golomb ruler with 10 marks and length 54"

for k in 11 12 13; do
  [ -f "out/k$k.txt" ] && [ -f "ckpt/k$((k - 1)).ckpt" ] || continue
  read -r diameter g count <<< "$(python3 -c "
import sys
import check_witness
k = int(sys.argv[1])
report = check_witness.Report()
rows = check_witness.parse_out_file(check_witness.pathlib.Path('out') / f'k{k}.txt', k, report)
column = check_witness.build_column(k, rows, report)
value = max(v for v in column.values() if v < check_witness.full_size(k))
n = check_witness.thresholds_of(column)[value]
print(n - 1, value, rows[n - 1][2])
" "$k")"
  loss=$((k * (k + 1) / 2 - g))
  if [ "$loss" -gt 0 ]; then
    probe "$k" "$diameter" $((loss - 1)) 0 ckpt out
    verdict $? "B&B finds nothing with |A+A| >= $((g + 1)) at k=$k D=$diameter (run checkpoints)"
  fi
  probe "$k" "$diameter" "$loss" "$count" ckpt out
  verdict $? "B&B finds $count sets with |A+A| >= $g at k=$k D=$diameter and the out-file witness (run checkpoints)"
done

python3 brute_small.py "$work/out" --kmin 3 --kmax 10 > "$work/brute.txt"
verdict $? "brute force agrees with g and counts for k <= 7 and the small diameters of k = 8..10"

python3 cnf840.py selftest "$CADICAL" > "$work/selftest.txt"
verdict $? "CNF formulas (whole, fixed diameter, cubes) agree with brute force on small boxes"

python3 cnf840.py generate 10 30 50 "$work/unsat.cnf" --symmetry
"$CADICAL" -q "$work/unsat.cnf" "$work/unsat.drat" > "$work/unsat.out"
grep -q '^s UNSATISFIABLE' "$work/unsat.out"
verdict $? "CNF k=10, A in [0,29], |A+A| >= s(10,30)+1 = 50 is UNSAT"
"$DRAT_TRIM" "$work/unsat.cnf" "$work/unsat.drat" -w > "$work/unsat.check" 2>&1
drat_verified "$work/unsat.check"
verdict $? "drat-trim verifies that proof"

python3 cnf840.py generate 10 31 51 "$work/sat.cnf" --symmetry
"$CADICAL" -q "$work/sat.cnf" > "$work/sat.out"
python3 cnf840.py decode 10 31 51 "$work/sat.out" > "$work/sat.decoded"
verdict $? "CNF k=10, A in [0,30], |A+A| >= s(10,31) = 51 is SAT with a decoded witness"
witness=$(sed -n 's/^witness \([0-9 ]*\) size.*/\1/p' "$work/sat.decoded")
python3 -c "
import sys
a = sorted(map(int, sys.argv[1].split()))
ok = len(a) == 10 and a[0] == 0 and a[-1] <= 30 and len({x + y for x in a for y in a}) >= 51
sys.exit(0 if ok else 1)
" "$witness"
verdict $? "decoded witness {$witness} recomputed from the definition"

python3 cnf840.py generate 10 30 49 "$work/sat_below.cnf" --symmetry
"$CADICAL" -q "$work/sat_below.cnf" > "$work/sat_below.out"
grep -q '^s SATISFIABLE' "$work/sat_below.out"
verdict $? "CNF k=10, A in [0,29], |A+A| >= s(10,30) = 49 is SAT"

size=$(stat -c %s "$work/unsat.drat")
head -c $((size / 2)) "$work/unsat.drat" > "$work/truncated.drat"
"$DRAT_TRIM" "$work/unsat.cnf" "$work/truncated.drat" -w > "$work/truncated.check" 2>&1
drat_verified "$work/truncated.check"
must_fail $? "drat-trim rejects the proof truncated to half its length"

: > "$work/empty.drat"
"$DRAT_TRIM" "$work/unsat.cnf" "$work/empty.drat" -w > "$work/empty.check" 2>&1
drat_verified "$work/empty.check"
must_fail $? "drat-trim rejects an empty proof"

python3 cnf840.py generate 10 31 51 "$work/sat_formula.cnf" --symmetry
"$DRAT_TRIM" "$work/sat_formula.cnf" "$work/unsat.drat" -w > "$work/wrong_formula.check" 2>&1
drat_verified "$work/wrong_formula.check"
must_fail $? "drat-trim rejects the proof against the satisfiable formula with box [0,30]"

if [ "$failures" -eq 0 ]; then echo "CONTROLS PASS"; else echo "CONTROLS FAIL ($failures)"; fi
[ "$failures" -eq 0 ]
