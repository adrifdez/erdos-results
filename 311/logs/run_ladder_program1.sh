#!/bin/bash
set -u
cd "$(dirname "$0")"
mkdir -p out
if [ ! -x bin/delta311 ]; then
  mkdir -p bin
  g++ -O2 -march=native -o bin/delta311 src/delta311.cpp -lgmpxx -lgmp || exit 1
fi
ARGS="6 2000000000 46 16"
python3 src/ladder311.py bin/delta311 out/control_27_50.jsonl out/logs_low 27 50 319 608435100 $ARGS || exit 1
python3 src/ladder311.py bin/delta311 out/control_61_70.jsonl out/logs_low 61 70 1 65852004707580 $ARGS || exit 1
python3 src/ladder311.py bin/delta311 out/state.jsonl out/logs 197 ${FINAL_N:-320} 232243427441943917305591409981503 43869977156751968590425408964706953947690565269730879689736587084000 $ARGS || exit 1
echo LADDER_DONE
