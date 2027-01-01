#!/usr/bin/env bash
set -uo pipefail
binary=${1:?binary}
out=${2:-tests/out/resume}
mkdir -p "$out"
chain_length=21
bound=65000000000000
common=(--threads 8 --phase-a-limit 16000000000 --chunk-work 40000000)
failures=0

run_reference() {
  rm -rf "$out/work_reference"
  "$binary" "$chain_length" "$bound" "${common[@]}" --work "$out/work_reference" \
    --summary "$out/summary_reference.txt" > /dev/null 2> "$out/log_reference.txt"
}

run_interrupted() {
  local name=$1 trigger=$2
  local work="$out/work_$name"
  rm -rf "$work"
  "$binary" "$chain_length" "$bound" "${common[@]}" --work "$work" \
    --summary "$out/summary_$name.txt" > /dev/null 2> "$out/log_${name}_first.txt" &
  local pid=$!
  until eval "$trigger" || ! kill -0 "$pid" 2> /dev/null; do sleep 0.05; done
  kill -KILL "$pid" 2> /dev/null
  wait "$pid" 2> /dev/null
  echo "$name: first run killed at trigger [$trigger]; saved: $(ls "$work" | tr '\n' ' ')"
  "$binary" "$chain_length" "$bound" "${common[@]}" --work "$work" \
    --summary "$out/summary_$name.txt" > /dev/null 2> "$out/log_${name}_second.txt"
  grep -m1 "resuming" "$out/log_${name}_second.txt" || echo "$name: second run started from scratch"
  echo "$name: chunks computed in the second run: $(grep -c " chunk [0-9]" "$out/log_${name}_second.txt")"
  python3 tools/compare_levels.py "$out/summary_reference.txt" "$out/summary_$name.txt" --label "resume $name" ||
    failures=$((failures + 1))
  if ! diff <(grep -E "^(answer|chain)" "$out/summary_reference.txt") <(grep -E "^(answer|chain)" "$out/summary_$name.txt"); then
    echo "FAIL resume $name: answer or chain differs"
    failures=$((failures + 1))
  fi
}

run_reference || failures=$((failures + 1))
run_interrupted killed_in_phase_a "grep -q 'phase A round \[4295' \"$out/log_killed_in_phase_a_first.txt\""
run_interrupted killed_in_phase_b "ls \"$out\"/work_killed_in_phase_b/chunk_10_3_of_*.bin > /dev/null 2>&1"
run_interrupted killed_in_level_11 "ls \"$out\"/work_killed_in_level_11/chunk_11_1_of_*.bin > /dev/null 2>&1"
echo "resume control failures: $failures"
exit $((failures > 0))
