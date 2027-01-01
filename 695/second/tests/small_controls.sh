#!/usr/bin/env bash
set -uo pipefail
binary=${1:?binary}
out=${2:?output directory}
brute=${3:-tests/out/brute}
mkdir -p "$out"
queries=("14 10000000" "12 10000000" "10 10000000" "9 9999991" "16 10000000" "11 5000011" "8 1000000" "13 7777777" "20 10000000" "6 100000")
declare -A settings=(
  [full_sieve]="--phase-a-limit 100000000000"
  [from_level2_tiny_paths]="--phase-a-limit 0 --exact-limit 128 --sieve-span 16 --sieve-limit 31 --task-work 64 --chunk-work 5000"
  [from_level2_no_progression_sieve]="--phase-a-limit 0 --exact-limit 128 --sieve-span 1000000000000"
  [from_level2_defaults]="--phase-a-limit 0"
  [middle_switch]="--phase-a-limit 20000 --exact-limit 128 --sieve-span 64 --sieve-limit 61"
  [single_thread]="--phase-a-limit 3000 --exact-limit 128 --sieve-span 32 --sieve-limit 37 --threads 1"
)
failures=0
for query in "${queries[@]}"; do
  read -r chain_length bound <<< "$query"
  for name in "${!settings[@]}"; do
    work="$out/work_${name}_H${chain_length}_B${bound}"
    rm -rf "$work"
    summary="$out/summary_${name}_H${chain_length}_B${bound}.txt"
    if ! "$binary" "$chain_length" "$bound" --threads 8 ${settings[$name]} --work "$work" --summary "$summary" \
        > /dev/null 2> "$out/log_${name}_H${chain_length}_B${bound}.txt"; then
      echo "FAIL run $name H=$chain_length B=$bound exited with an error"
      failures=$((failures + 1))
      continue
    fi
    rm -rf "$work"
    if ! python3 tools/compare_levels.py "$brute/brute_H${chain_length}_B${bound}.txt" "$summary" \
        --label "brute vs $name H=$chain_length B=$bound"; then
      failures=$((failures + 1))
    fi
    if ! grep -q "^height_checks all ok" "$summary"; then
      echo "FAIL height checks in $summary"
      failures=$((failures + 1))
    fi
  done
done
echo "small controls failures: $failures"
exit $((failures > 0))
