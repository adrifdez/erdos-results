#!/bin/bash
cd "$(dirname "$0")"
for n in "$@"; do
  claim=$(python3 -c "
import json, sys
for line in open('claims.jsonl'):
    d = json.loads(line)
    if d['N'] == int(sys.argv[1]): print(d['mu_num'] + '/' + d['mu_den'])
" "$n")
  echo "$(date -Is) start N=$n" >> queue.log
  taskset -c 0-7 nice -n 10 python3 run_bnb.py "$n" --claim "$claim" --parts 8 --binary "${REFEREE_BINARY:-./bnb5}" --flags="${REFEREE_FLAGS:---matching}" --out "results/${REFEREE_PREFIX:-main}_$n.json" >> queue.log 2>&1
  echo "$(date -Is) end N=$n" >> queue.log
done
