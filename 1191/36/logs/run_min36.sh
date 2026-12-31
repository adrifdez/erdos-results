#!/bin/bash
set -u
cd "$(dirname "$0")"
N=${N:-36}
NUM=${NUM:-722}
DEN=${DEN:-529}
PIECES=${PIECES:-1024}
DEPTH=${DEPTH:-5}
WORKERS=${WORKERS:-8}
mkdir -p out bin
[ -x bin/rho1 ] || gcc -O3 -march=native -DWORDS=28 -o bin/rho1 src/rho1.c || exit 1
run_piece() {
  local p=$1
  local file
  file=$(printf "out/piece_%04d.txt" "$p")
  grep -q '^RESULT' "$file" 2>/dev/null && return 0
  ./bin/rho1 "$N" "$NUM" "$DEN" min "$PIECES" "$p" "$DEPTH" out/shared_bound.txt > "$file.tmp" && mv "$file.tmp" "$file"
}
export -f run_piece
export N NUM DEN PIECES DEPTH
seq 0 $((PIECES - 1)) | xargs -P "$WORKERS" -I{} bash -c 'run_piece {}'
done_count=$(grep -l '^RESULT' out/piece_*.txt 2>/dev/null | wc -l)
echo "pieces done $done_count of $PIECES"
grep -h '^FOUND' out/piece_*.txt | awk '{split($3,f,"/"); print f[1]/f[2], $0}' | sort -g | head -3
[ "$done_count" -eq "$PIECES" ] && echo MIN_DONE
