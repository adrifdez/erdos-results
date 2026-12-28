#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
root="$(cd "$(dirname "$0")" && pwd)"
cd "$root"
bases="$1"
scope="$2"
work="$(mktemp -d "$root/tmp/cross18.XXXXXX")"
flags=()
[ "$scope" = every ] && flags=(--every-decomposition)
nice bin/two_layer_search "${flags[@]}" --print-first-layer < "$bases" 2> /dev/null | nauty-labelg -q | sort -u > "$work/fast_middle"
if [ "$scope" = every ]; then
  nice bin/extend_by_independent_set --plus --size 4 --min-chi 5 --max-alpha 4 < "$bases" 2> /dev/null | nauty-labelg -q | sort -u > "$work/slow_middle"
  cmp "$work/fast_middle" "$work/slow_middle"
fi
nice bin/two_layer_search "${flags[@]}" < "$bases" 2> /dev/null | nauty-labelg -q | sort -u > "$work/fast_maximal"
nice bin/extend_by_independent_set --maximal --size 4 --min-chi 6 --max-alpha 4 < "$work/fast_middle" 2> /dev/null | nauty-labelg -q | sort -u > "$work/slow_maximal"
wc -l "$work"/*
cmp "$work/fast_maximal" "$work/slow_maximal"
rm -rf "$work"
echo "fast and slow programs agree"
