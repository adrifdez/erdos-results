#!/bin/bash
set -u
cd "$(dirname "$0")"
THREADS=${THREADS:-28}
NMIN=${NMIN:-1}
NMAX=${NMAX:-70}
FULL_UPTO=${FULL_UPTO:-40}
OUT=${OUT:-results}
mkdir -p "$OUT" bin

build() {
  local name=$1
  if [ ! -x "bin/$name" ] || [ "$name.cpp" -nt "bin/$name" ]; then
    g++ -O3 -march=native -std=c++17 -pthread -o "bin/$name.tmp" "$name.cpp" || exit 1
    mv "bin/$name.tmp" "bin/$name"
  fi
}
build p352
build check352

field() { awk -v k="$2" '$1==k{print $2}' "$1" 2>/dev/null; }

for N in $(seq "$NMIN" "$NMAX"); do
  D="$OUT/N$N"
  mkdir -p "$D"
  MODE=compact
  [ "$N" -le "$FULL_UPTO" ] && MODE=full
  while [ "$(field "$D/result.txt" status)" != "EXACT" ]; do
    if [ -f "$D/hint" ]; then
      T0=$(cat "$D/hint")
    else
      PREV=$(field "$OUT/N$((N - 1))/result.txt" f)
      T0=$(( ${PREV:-2} - 1 ))
      [ "$T0" -lt 1 ] && T0=1
      echo "$T0" > "$D/hint.tmp" && mv "$D/hint.tmp" "$D/hint"
    fi
    echo "$(date -Is) N=$N start mode=$MODE T0=$T0 threads=$THREADS"
    bin/p352 "$N" "$T0" "$MODE" "$THREADS" "$D" > "$D/run.log" 2>&1
    rc=$?
    if [ "$rc" -eq 4 ]; then
      echo "$(date -Is) N=$N no set above T0=$T0; retrying with T0=$((T0 - 1))"
      rm -rf "$D/parts" "$D/result.txt"
      echo "$((T0 - 1))" > "$D/hint.tmp" && mv "$D/hint.tmp" "$D/hint"
      continue
    fi
    if [ "$rc" -ne 0 ]; then
      echo "$(date -Is) N=$N prover failed with exit code $rc"
      exit 1
    fi
  done
  if [ ! -f "$D/check.txt" ]; then
    START=$(date +%s)
    bin/check352 "$D/result.txt" "$D/parts" "$THREADS" > "$D/check.tmp" 2>&1
    echo "check_wall_seconds $(( $(date +%s) - START ))" >> "$D/check.tmp"
    mv "$D/check.tmp" "$D/check.txt"
  fi
  echo "$(date -Is) N=$N f=$(field "$D/result.txt" f) cpu=$(field "$D/result.txt" cpu_seconds) $(head -1 "$D/check.txt" | cut -c1-40)"
done
grep -h "^VERIFIED\|^REJECTED" "$OUT"/N*/check.txt | sort -t= -k2 -n > "$OUT/summary.tmp" && mv "$OUT/summary.tmp" "$OUT/summary.txt"
