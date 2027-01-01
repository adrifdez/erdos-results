#!/usr/bin/env bash
set -uo pipefail
binary=${1:?binary}
out=${2:-tests/out/scaling}
mkdir -p "$out"
cases=(
  "H21_s3.10e7 21 65000000000000 16000000000"
  "H22_s1.03e8 22 433142367554861 60000000000"
  "H22_s2.07e8 22 866284735109723 110000000000"
)
for entry in "${cases[@]}"; do
  read -r name chain_length bound limit <<< "$entry"
  rm -rf "$out/work_$name"
  /usr/bin/time -v -o "$out/resources_$name.txt" "$binary" "$chain_length" "$bound" --threads 8 \
    --phase-a-limit "$limit" --work "$out/work_$name" --summary "$out/summary_$name.txt" > /dev/null \
    2> "$out/log_$name.txt"
  cp "$out/work_$name/timing.txt" "$out/timing_$name.txt"
  rm -rf "$out/work_$name"
  echo "$name done: $(grep -E 'Elapsed|User time|System time|Maximum resident' "$out/resources_$name.txt" | tr -s ' \t' ' ' | tr '\n' ';')"
done
python3 tools/estimate_time.py "$out"
