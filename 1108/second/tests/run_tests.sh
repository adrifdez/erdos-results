#!/usr/bin/env bash
set -uo pipefail
cd "$(dirname "$0")/.."
THREADS=${THREADS:-4}
BRUTE_MAX=${BRUTE_MAX:-22}
mkdir -p bin out

g++ -O3 -march=native -std=c++17 -Wall -Wextra -o bin/powerful_sums src/powerful_sums.cpp -lgmp -lpthread || exit 1
for variant in 1 2 3; do
  g++ -O3 -march=native -std=c++17 -DBROKEN_VARIANT=$variant -o bin/broken$variant src/powerful_sums.cpp -lgmp -lpthread || exit 1
done

if [ ! -s out/brute_1_$BRUTE_MAX.txt ]; then
  python3 brute/brute.py 1 "$BRUTE_MAX" > out/brute_1_$BRUTE_MAX.tmp && mv out/brute_1_$BRUTE_MAX.tmp out/brute_1_$BRUTE_MAX.txt
fi

run_range() {
  local label=$1 binary=$2 first=$3 last=$4
  shift 4
  mkdir -p out/runs/$label
  for n in $(seq "$first" "$last"); do
    local extra=()
    for arg in "$@"; do
      if [ "$arg" = "SPLIT_LOW_HEAVY" ]; then
        extra+=("--split" "$((n - 5))")
      else
        extra+=("$arg")
      fi
    done
    if [ ! -s out/runs/$label/N$n.txt ]; then
      "$binary" --n "$n" --threads "$THREADS" "${extra[@]}" --out out/runs/$label/N$n.txt > /dev/null 2>> out/runs/$label/stderr.txt
    fi
  done
}

run_range default bin/powerful_sums 1 32
run_range mixed bin/powerful_sums 1 28 --mask-bound 5 --csr-bound 13
run_range allmitm bin/powerful_sums 1 24 --mask-bound 0 --csr-bound 0
run_range allcsr bin/powerful_sums 1 24 --mask-bound 0 --csr-bound 1000000
run_range lowsplit bin/powerful_sums 4 24 --split 3 --csr-bound 30
run_range lowheavy bin/powerful_sums 6 25 SPLIT_LOW_HEAVY --mask-bound 7 --csr-bound 60
run_range filter1 bin/powerful_sums 1 26 --filter-bits 1 --guard-bits 1
run_range split17 bin/powerful_sums 29 32 --split 17
run_range split13 bin/powerful_sums 29 32 --split 13
run_range bounds bin/powerful_sums 29 31 --mask-bound 13 --csr-bound 1000
run_range mixedlarge bin/powerful_sums 29 30 --mask-bound 5 --csr-bound 13
for variant in 1 2 3; do
  run_range broken${variant}_default bin/broken$variant 1 28
  run_range broken${variant}_mixed bin/broken$variant 1 22 --mask-bound 5 --csr-bound 13
done

runs() {
  local label=$1 first=$2 last=$3
  for n in $(seq "$first" "$last"); do printf 'out/runs/%s/N%d.txt ' "$label" "$n"; done
}

summary=out/test_summary.txt
: > "$summary"
check() {
  local expectation=$1
  shift
  local log
  log=$(python3 tests/compare.py "$@")
  local code=$?
  echo "$log" > "out/compare_${2#--label=}.txt"
  local verdict
  if [ "$expectation" = pass ]; then
    if [ $code -eq 0 ]; then verdict="ok (passes as required)"; else verdict="PROBLEM (should pass)"; fi
  else
    if [ $code -ne 0 ]; then verdict="ok (fails as required)"; else verdict="PROBLEM (should fail)"; fi
  fi
  echo "$(echo "$log" | tail -1) -> $verdict" | tee -a "$summary"
}

B=out/brute_1_$BRUTE_MAX.txt
check pass brute --label=brute_default "$B" $(runs default 1 "$BRUTE_MAX")
check pass brute --label=brute_mixed "$B" $(runs mixed 1 "$BRUTE_MAX")
check pass brute --label=brute_allmitm "$B" $(runs allmitm 1 "$BRUTE_MAX")
check pass brute --label=brute_allcsr "$B" $(runs allcsr 1 "$BRUTE_MAX")
check pass brute --label=brute_filter1 "$B" $(runs filter1 1 "$BRUTE_MAX")
check pass same --label=same_lowsplit $(runs lowsplit 4 24) -- $(runs default 4 24)
check pass same --label=same_lowheavy $(runs lowheavy 6 25) -- $(runs default 6 25)
check pass same --label=same_mixed $(runs mixed 1 28) -- $(runs default 1 28)
check pass same --label=same_allmitm $(runs allmitm 1 24) -- $(runs default 1 24)
check pass same --label=same_allcsr $(runs allcsr 1 24) -- $(runs default 1 24)
check pass same --label=same_filter1 $(runs filter1 1 26) -- $(runs default 1 26)
check pass same --label=same_split17 $(runs split17 29 32) -- $(runs default 29 32)
check pass same --label=same_split13 $(runs split13 29 32) -- $(runs default 29 32)
check pass same --label=same_bounds $(runs bounds 29 31) -- $(runs default 29 31)
check pass same --label=same_mixedlarge $(runs mixedlarge 29 30) -- $(runs default 29 30)
check pass published --label=published_default tests/published_le32.txt $(runs default 1 32)
for variant in 1 2 3; do
  check fail brute --label=brute_broken${variant}_default "$B" $(runs broken${variant}_default 1 "$BRUTE_MAX")
  check fail brute --label=brute_broken${variant}_mixed "$B" $(runs broken${variant}_mixed 1 "$BRUTE_MAX")
  check fail same --label=same_broken${variant}_default $(runs default 1 28) -- $(runs broken${variant}_default 1 28)
done

{
  echo "timing (threads=$THREADS, default settings)"
  for n in 28 29 30 31 32; do
    printf 'N=%d ' "$n"
    grep -E '^(mitm_primes|split|seconds_mitm|seconds_tables|seconds_blocks|seconds_total|C) ' out/runs/default/N$n.txt | tr '\n' ' '
    echo
  done
  for label in split17 split13; do
    for n in 29 30 31 32; do
      printf '%s N=%d ' "$label" "$n"
      grep -E '^(mitm_primes|split|seconds_mitm|seconds_blocks|seconds_total) ' out/runs/$label/N$n.txt | tr '\n' ' '
      echo
    done
  done
} | tee out/timing_default.txt
echo "summary in $summary"
grep -c PROBLEM "$summary" && exit 1
exit 0
