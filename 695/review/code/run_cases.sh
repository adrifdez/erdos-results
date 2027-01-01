#!/bin/bash
set -u
BIN=${1:-./chains_b0}
export OMP_NUM_THREADS=${OMP_NUM_THREADS:-8}
CASES="14:100000000 13:14619833 13:14619832 12:54321987 10:99999999 9:2879 9:2878 8:1000000 6:777777 3:1000 2:100 11:66666667 14:36449279 14:36449278 12:1266767 12:1266766"
for c in $CASES; do
  H=${c%%:*}
  B=${c##*:}
  MID=$(( (H + 2) / 2 ))
  FULL=$(( H < 14 ? H : 14 ))
  for jd in 2 3 $MID $FULL; do
    if [ $jd -gt $H ]; then continue; fi
    for segopt in "" "--seg 12288 --w0 24576"; do
      OUT=$(nice -n 19 taskset -c 0-7 $BIN $H $B $jd $segopt --print 100000000 2>&1)
      COUNTS=$(echo "$OUT" | grep '^COUNTS' | cut -d' ' -f2-)
      TOP=$(echo "$OUT" | grep '^TOP' | cut -d: -f2-)
      FATAL=$(echo "$OUT" | grep FATAL)
      echo "RUN $H $B jd=$jd seg=[${segopt}] COUNTS $COUNTS TOP$TOP $FATAL"
    done
  done
done
