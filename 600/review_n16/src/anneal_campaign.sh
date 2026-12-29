#!/bin/bash
cd "${REF600_DIR:-.}"
mkdir -p logs/anneal
calibrate() {
  n=$1; m=$2; k=$3; seconds=$4
  out=$(taskset -c 0-7 nice -n 10 ./anneal $n $m $k 7 $seconds 2000000 | head -1)
  echo "$(date -u +%FT%TZ) n=$n m=$m k=$k limit=${seconds}s: $out" >> logs/anneal/calibration.log
}
calibrate 13 45 3 120 &
calibrate 14 52 3 120 &
calibrate 15 60 3 120 &
calibrate 16 64 3 120 &
calibrate 13 39 2 120 &
calibrate 14 44 2 120 &
calibrate 15 51 2 120 &
calibrate 16 57 2 120 &
wait
calibrate 13 46 3 120 &
calibrate 14 53 3 120 &
calibrate 15 61 3 120 &
calibrate 13 40 2 120 &
calibrate 14 45 2 120 &
calibrate 15 52 2 120 &
calibrate 16 58 2 120 &
calibrate 11 37 3 120 &
wait
for seed in 101 102 103 104 105 106; do
  (taskset -c 0-7 nice -n 10 ./anneal 16 65 3 $seed ${SEARCH_SECONDS:-1200} 2000000 > logs/anneal/n16_m65_seed$seed.txt) &
done
for seed in 201 202; do
  (taskset -c 0-7 nice -n 10 ./anneal 16 66 3 $seed ${SEARCH_SECONDS:-1200} 2000000 > logs/anneal/n16_m66_seed$seed.txt) &
done
wait
echo "$(date -u +%FT%TZ) ANNEAL DONE" >> logs/anneal/calibration.log
