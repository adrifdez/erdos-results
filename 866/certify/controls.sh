#!/usr/bin/env bash
set -uo pipefail
tools="${TOOLS:?set TOOLS to the folder that holds cadical and drat-trim}"
source="${1:-../data/chains/k7}"
goal=16
bound=11
work="$(mktemp -d controls.XXXXXX)"
trap 'rm -rf "$work"' EXIT
failures=0

fresh() { rm -rf "$work/chain"; mkdir "$work/chain"; for file in "$source"/N*.tuples; do name="${file##*/}"; [ "$((10#${name:1:2}))" -le "$goal" ] && cp "$file" "$work/chain/"; done; }
last() { ls "$work/chain" | sort | tail -1; }
damaged() { ! diff -rq "$work/chain" "$work/intact" > /dev/null; }
expect() {
  local label="$1" status_wanted="$2" pattern="$3" claimed="$4"
  local output status
  output="$(python3 check.py "$work/chain" 7 "$tools" "$goal" "$claimed" 2>&1)"
  status=$?
  if [ "$status" = "$status_wanted" ] && grep -qE "$pattern" <<< "$output"; then
    echo "OK $label"
  else
    echo "FAILED $label: status $status"; tail -3 <<< "$output"; failures=$((failures + 1))
  fi
}

fresh; cp -r "$work/chain" "$work/intact"
expect "intact chain accepted" 0 '"accepted": true' "$bound"
expect "false bound rejected" 1 '"claimed": 10, "accepted": false' "$((bound - 1))"
rm "$work/chain/$(last)"; damaged || exit 1
expect "missing last step rejected" 1 '"proved": "g_7\(16\) <= 12".*"accepted": false' "$bound"
fresh; rm "$work/chain/$(ls "$work/chain" | sed -n 2p)"; damaged || exit 1
expect "gap in the chain rejected" 1 'gap in chain' "$bound"
fresh; file="$work/chain/$(last)"; head -c 0 "$file" > "$file.empty"; mv "$file.empty" "$file"; damaged || exit 1
expect "empty tuple list rejected" 1 'solver returned 10' "$bound"
fresh; file="$work/chain/$(last)"; awk 'NR == 1 { $2 = $1 } { print }' "$file" > "$file.new"; mv "$file.new" "$file"; damaged || exit 1
expect "repeated integer rejected" 1 'bad tuple' "$bound"
fresh; file="$work/chain/$(last)"; awk 'NR == 1 { $7 = 40 } { print }' "$file" > "$file.new"; mv "$file.new" "$file"; damaged || exit 1
expect "sum out of range rejected" 1 'bad tuple' "$bound"
fresh; first="$(ls "$work/chain" | sed -n 1p)"; mv "$work/chain/$first" "$work/chain/N05_r00.tuples"; damaged || exit 1
expect "step moved to a smaller N rejected" 1 'bad tuple|solver returned 10' "$bound"
echo "failures $failures"
exit "$((failures > 0))"
