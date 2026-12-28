#!/usr/bin/env bash
set -uo pipefail
folder="$1"
tools="$2"
output="$3"
mkdir -p "$output"
printf "%s\n" 9 7 8 10 11 6 12 13 5 14 15 16 17 4 3 2 | xargs -P "${CHECK_JOBS:-16}" -I{} sh -c 'python3 check.py "$0" {} "$1" 40 $((19 - {})) > "$2/s{}.log" 2>&1' "$folder" "$tools" "$output"
grep -h accepted "$output"/s*.log | sort -t: -k2 -n
echo "accepted: $(grep -l '"accepted": true' "$output"/s*.log | wc -l) of 16"
