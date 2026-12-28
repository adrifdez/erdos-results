#!/usr/bin/env bash
set -euo pipefail
tools="${TOOLS:?set TOOLS to the folder that holds cadical and drat-trim}"
tables="${TABLES:-../data/tables}"
chains="${CHAINS:-../data/chains}"
goal="${1:?usage: check_all.sh N}"
mkdir -p checked
one() {
  local terms="$1" bound status=0
  bound="$(awk -v n="$2" '$2 == n { print $4 }' "$3/k$terms.txt")"
  [ -n "$bound" ] || { echo "no value for k=$terms" >&2; return 1; }
  python3 check.py "$5/k$terms" "$terms" "$4" "$2" "$bound" > "checked/k${terms}_N$2.jsonl" || status=$?
  tail -n 1 "checked/k${terms}_N$2.jsonl"
  return "$status"
}
export -f one
printf '%s\n' ${TERMS:-6 7 8 9 10} | xargs -P "${WORKERS:-5}" -I{} bash -c 'set -euo pipefail; one "$@"' _ {} "$goal" "$tables" "$tools" "$chains"
