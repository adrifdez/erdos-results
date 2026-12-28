#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
root="$(cd "$(dirname "$0")" && pwd)"
cd "$root"
export THREADS="${THREADS:-4}"
run_dir="${RUN_DIR:-$root/run18}"
[ -s "$run_dir/maximal18.g6" ] || { echo "run.sh has not finished: $run_dir/maximal18.g6 is missing" >&2; exit 1; }

checked="$(nice bin/select_graphs --maximal --min-chi 6 --min-alpha 4 --max-alpha 4 < "$run_dir/maximal18.g6" 2> /dev/null | wc -l)"
[ "$checked" = "$(wc -l < "$run_dir/maximal18.g6")" ] || { echo "some graphs of maximal18.g6 fail the direct check" >&2; exit 1; }

./closure.sh "$run_dir/maximal18.g6" "$run_dir/closure18.g6" 6 4 "$THREADS"

scratch="$(mktemp -d "$run_dir/last.XXXXXX")"
pids=()
for ((index = 0; index < THREADS; ++index)); do
  (awk -v n="$THREADS" -v r="$index" 'NR % n == r' "$run_dir/closure18.g6" \
    | nice bin/extend_by_independent_set --maximal --size 4 --min-chi 7 --max-alpha 4 2> "$scratch/log.$index" \
    | nauty-labelg -q | sort -u > "$scratch/part.$index") &
  pids+=($!)
done
for pid in "${pids[@]}"; do wait "$pid"; done
reads="$(awk '{ total += $2 } END { print total }' "$scratch"/log.*)"
[ "$reads" = "$(wc -l < "$run_dir/closure18.g6")" ] || { echo "last step read $reads graphs only" >&2; exit 1; }
sort -m -u "$scratch"/part.* > "$run_dir/order22_alpha4.g6"
rm -rf "$scratch"

echo "maximal 18: $(wc -l < "$run_dir/maximal18.g6")"
echo "closure 18: $(wc -l < "$run_dir/closure18.g6")"
echo "22 vertices, chi >= 7, alpha 4: $(wc -l < "$run_dir/order22_alpha4.g6")"
./branches.sh
