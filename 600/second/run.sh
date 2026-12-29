#!/usr/bin/env bash
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
[ -f "$here/params.env" ] && source "$here/params.env"
n="${1:-${N:-16}}"
k="${2:-${K:-3}}"
e="${3:-${E:-65}}"
workers="${WORKERS:-8}"
[ "$e" -ge 1 ] || { echo "E must be at least 1" >&2; exit 2; }

run_dir="$here/runs/n$n-k$k-E$e${RUN_TAG:+-$RUN_TAG}"
mkdir -p "$run_dir/results" "$run_dir/work"
cd "$here"

if [ ! -s "$run_dir/cases.txt" ]; then
  python3 seqgen.py "$n" "$k" "$e" > "$run_dir/cases.tmp"
  mv "$run_dir/cases.tmp" "$run_dir/cases.txt"
fi

{
  echo "started $(date -u +%FT%TZ) host-cores $(nproc) workers $workers"
  echo "cadical $("${CADICAL:-cadical}" --version)"
  sha256sum seqgen.py encode.py solve_case.py driver.py summarize.py checker.py run.sh "$run_dir/cases.txt"
} >> "$run_dir/provenance.txt"

find "$run_dir/work" -type f -delete
find "$run_dir/results" -name '*.tmp*' -delete

python3 driver.py "$n" "$k" "$run_dir" "$workers" 2>&1 | tee -a "$run_dir/driver.log"
python3 summarize.py "$n" "$k" "$e" "$run_dir" | tee "$run_dir/summary.txt"
