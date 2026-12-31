#!/bin/bash
set -u
cd "$(dirname "$0")"
WORKERS=${WORKERS:-8}
mkdir -p out bin
[ -x bin/rho1 ] || gcc -O3 -march=native -DWORDS=28 -o bin/rho1 ../first/rho1.c || exit 1
if [ ! -x bin/mutant_envelope ]; then
  sed 's#: scaled / den;#: (scaled - 1) / den;#' ../first/rho1.c > bin/mutant_envelope.c
  sed 's#if (test_bit(comp, step)) continue;##' ../first/rho1.c > bin/mutant_comp.c
  sed 's#out_limit\[j\] - triangle(j - k)#out_limit[j] - triangle(j - k + 1)#' ../first/rho1.c > bin/mutant_gap.c
  for m in envelope comp gap; do
    cmp -s ../first/rho1.c "bin/mutant_$m.c" && { echo "mutant $m unchanged"; exit 1; }
    gcc -O3 -march=native -DWORDS=28 -o "bin/mutant_$m" "bin/mutant_$m.c" || exit 1
  done
fi
declare -A RHO=(
  [21]="147 128" [22]="147 128" [23]="94 81" [24]="341 288" [25]="695 576" [26]="206 169" [27]="149 121"
  [28]="61 49" [29]="495 392" [30]="185 144" [31]="1013 784" [32]="885 676" [33]="1112 841" [34]="1201 900"
)
tasks=out/tasks.txt
: > "$tasks"
RHO[35]="1290 961"
for n in 35 34 33; do
  parts=$(( n == 33 ? 16 : 32 ))
  for p in $(seq 0 "$parts"); do
    echo "lt_${n}_piece_${p} $n ${RHO[$n]} lt $parts $p 4" >> "$tasks"
  done
done
for n in $(seq 32 -1 21); do
  echo "lt_${n} $n ${RHO[$n]} lt" >> "$tasks"
  echo "le_${n} $n ${RHO[$n]} le" >> "$tasks"
done
for n in $(seq 27 -1 21); do
  echo "min_${n} $n 5 4 min" >> "$tasks"
done
echo "mutant_envelope_le_24 MUTANT envelope 24 341 288 le" >> "$tasks"
echo "mutant_comp_le_24 MUTANT comp 24 341 288 le" >> "$tasks"
echo "mutant_gap_le_24 MUTANT gap 24 341 288 le" >> "$tasks"
for n in $(seq 20 -1 1); do
  echo "min_${n} $n 6 5 min" >> "$tasks"
done
run_task() {
  local name=$1
  shift
  local file="out/$name.txt"
  grep -q '^RESULT' "$file" 2>/dev/null && return 0
  local binary=./bin/rho1
  if [ "$1" = MUTANT ]; then
    binary="./bin/mutant_$2"
    shift 2
  fi
  "$binary" "$@" > "$file.tmp" && mv "$file.tmp" "$file"
}
export -f run_task
xargs -P "$WORKERS" -L 1 bash -c 'run_task "$@"' _ < "$tasks"
missing=$(while read -r name rest; do grep -q '^RESULT' "out/$name.txt" 2>/dev/null || echo "$name"; done < "$tasks" | wc -l)
echo "tasks missing $missing"
[ "$missing" -eq 0 ] && echo CONTROLS_DONE
