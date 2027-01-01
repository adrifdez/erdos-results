#!/bin/bash
set -u
cd "$(dirname "$0")"
mkdir -p out/par out/logs
if [ ! -x bin/delta311 ]; then
  mkdir -p bin
  g++ -O2 -march=native -o bin/delta311 src/delta311.cpp -lgmpxx -lgmp || exit 1
fi
export ARGS="6 2000000000 46 8"
WORKERS=${WORKERS:-5}
run_one() {
  local n=$1 num=$2 den=$3
  grep -q '"N"' "out/par/state_$n.jsonl" 2>/dev/null && return 0
  ( ulimit -v $((24 * 1024 * 1024)); python3 src/ladder311.py bin/delta311 "out/par/state_$n.jsonl" out/logs "$n" "$n" "$num" "$den" $ARGS ) > "out/par/run_$n.txt" 2>&1
}
export -f run_one
xargs -P "$WORKERS" -L 1 bash -c 'run_one "$@"' _ < bounds.txt
done_count=$(cat out/par/state_*.jsonl 2>/dev/null | grep -c '"N"')
echo "values done $done_count of $(wc -l < bounds.txt)"
[ "$done_count" -eq "$(wc -l < bounds.txt)" ] && echo PAR_DONE
