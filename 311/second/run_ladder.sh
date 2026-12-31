#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p out/tests
g++ -O3 -march=native -fopenmp -std=c++17 -o delta311b delta311b.cpp -lgmpxx -lgmp
g++ -O3 -march=native -std=c++17 -o bf311 bf311.cpp
./bf311 26 > out/tests/bf_1_26.txt
./delta311b --from 1 --to 26 --bound 1 --threads 8 > out/tests/small_1_26.jsonl
./delta311b --from 27 --to 50 --bound 319/608435100 --threads 8 > out/tests/lad_27_50.jsonl
./delta311b --from 51 --to 66 --bound 68194627/4024733122397398320 --threads 8 > out/tests/v5_51_66.jsonl
./delta311b --from 197 --to 220 --threads 8 --split-bits 50 \
  --bound 232243427441943917305591409981503/43869977156751968590425408964706953947690565269730879689736587084000 \
  > out/tests/check_197_220.jsonl
nice -n 19 ./delta311b --from 221 --to 342 --threads 8 --split-bits 55 --goal 3e10 --verify-rate 0 --verbose \
  --bound 25653222787198974342011822519/47770176319902242648315015924938743233420401955089788596407949112000 \
  --dump-refuted out/dump_ladder.jsonl --dump-rate 0.00000002 \
  --out out/state2.jsonl
python3 audit311.py out/dump_ladder.jsonl 1
