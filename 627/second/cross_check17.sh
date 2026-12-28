#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
root="$(cd "$(dirname "$0")" && pwd)"
chunk="$1"
chunks="$2"
middle_list="$3"
threads=3
mkdir -p "$root/tmp/cross17"
pids=()
for ((worker = 0; worker < threads; ++worker)); do
  (awk -v n=$((chunks * threads)) -v r=$((chunk * threads + worker)) 'NR % n == r' "$middle_list" \
    | nice "$root/bin/extend_by_independent_set" --maximal --size 4 --min-chi 6 --max-alpha 4 \
    | nauty-labelg -q | sort -u > "$root/tmp/cross17/part_${chunk}_$worker.g6") &
  pids+=($!)
done
for pid in "${pids[@]}"; do wait "$pid"; done
