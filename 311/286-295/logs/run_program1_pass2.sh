#!/bin/bash
set -u
cd "$(dirname "$0")"
mkdir -p out/par out/logs
if [ ! -x bin/delta311 ]; then
  mkdir -p bin
  g++ -O2 -march=native -o bin/delta311 src/delta311.cpp -lgmpxx -lgmp || exit 1
fi
ARGS="6 2000000000 46 8"
MEMORY_GB=${MEMORY_GB:-38}
WAIT_FOR=${WAIT_FOR:-895014 895522}
run_one() {
  local n=$1 num=$2 den=$3
  grep -q '"N"' "out/par/state_$n.jsonl" 2>/dev/null && return 0
  ( ulimit -v $((MEMORY_GB * 1024 * 1024)); python3 src/ladder311.py bin/delta311 "out/par/state_$n.jsonl" out/logs "$n" "$n" "$num" "$den" $ARGS ) > "out/par/run_$n.txt" 2>&1
}
first=$(sed -n 1p bounds.txt)
second=$(sed -n 2p bounds.txt)
run_one $first &
first_pid=$!
for pid in $WAIT_FOR; do
  while kill -0 "$pid" 2>/dev/null; do sleep 60; done
done
run_one $second &
second_pid=$!
wait $first_pid $second_pid
done_count=$(cat out/par/state_*.jsonl 2>/dev/null | grep -c '"N"')
echo "values done $done_count of $(wc -l < bounds.txt)"
[ "$done_count" -eq "$(wc -l < bounds.txt)" ] && echo PAR2_DONE
