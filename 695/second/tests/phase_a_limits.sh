#!/usr/bin/env bash
set -uo pipefail
binary=${1:?binary}
reference=${2:?summary of H=21, B=65000000000000 with j0 = 9}
out=${3:-tests/out/phase_a_limits}
mkdir -p "$out"
failures=0
for entry in "7 4000000000" "8 8000000000" "12 200000000000"; do
  read -r top limit <<< "$entry"
  rm -rf "$out/work_j0_$top"
  "$binary" 21 65000000000000 --threads 8 --phase-a-limit "$limit" --work "$out/work_j0_$top" \
    --summary "$out/summary_H21_j0_$top.txt" > /dev/null 2> "$out/log_H21_j0_$top.txt" || failures=$((failures + 1))
  rm -rf "$out/work_j0_$top"
  grep "^phase_a_levels" "$out/summary_H21_j0_$top.txt"
  python3 tools/compare_levels.py "$reference" "$out/summary_H21_j0_$top.txt" \
    --label "H=21 B=65000000000000: Phase A to level 9 vs Phase A to level $top" || failures=$((failures + 1))
  if diff <(grep -E "^(answer|chain)" "$reference") <(grep -E "^(answer|chain)" "$out/summary_H21_j0_$top.txt"); then
    echo "PASS same answer and chain with j0 = $top"
  else
    echo "FAIL answer or chain differs with j0 = $top"
    failures=$((failures + 1))
  fi
done
echo "phase A limit failures: $failures"
exit $((failures > 0))
