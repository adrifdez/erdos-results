#!/bin/bash
set -u
cd "$(dirname "$0")"
N=${N:-36}
BOUND=${BOUND:-722/529}
MODE=${MODE:-strict}
PARTS=${PARTS:-256}
DEPTH=${DEPTH:-10}
WORKERS=${WORKERS:-8}
mkdir -p out bin
[ -x bin/profile2 ] || gcc -O3 -march=native -o bin/profile2 src/profile2.c || exit 1
run_part() {
  local p=$1
  local file
  file=$(printf "out/%s_part_%04d.txt" "$MODE" "$p")
  grep -q '^RESULT' "$file" 2>/dev/null && return 0
  ./bin/profile2 "$N" "$BOUND" "$MODE" -p "$p/$PARTS" -d "$DEPTH" > "$file.tmp" && mv "$file.tmp" "$file"
}
export -f run_part
export N BOUND MODE PARTS DEPTH
seq 0 $((PARTS - 1)) | xargs -P "$WORKERS" -I{} bash -c 'run_part {}'
done_count=$(grep -l '^RESULT' out/${MODE}_part_*.txt 2>/dev/null | wc -l)
found_count=$(grep -l 'verdict=FOUND' out/${MODE}_part_*.txt 2>/dev/null | wc -l)
nodes=$(grep -h '^RESULT' out/${MODE}_part_*.txt | sed 's/.*nodes=//' | awk '{s+=$1} END{print s}')
echo "parts done $done_count of $PARTS, found in $found_count, nodes $nodes"
[ "$done_count" -eq "$PARTS" ] && [ "$found_count" -eq 0 ] && echo "VERDICT NONE"
[ "$found_count" -gt 0 ] && echo "VERDICT FOUND"
