#!/bin/bash
cd "${REF600_DIR:-.}"
limit_kb=$((4 * 1024 * 1024))
deadline=$(date -d "${1:-07:20} UTC" +%s)
stop_all() {
  echo "$(date -u +%FT%TZ) watchdog: $1, stopping degseq run" >> logs/pipeline.log
  for p in $(pgrep -f "python3 sat600_v3.py --n 16 --k 3 --m 65 --deltas 11,10,9"); do kill -9 $p; done
  sleep 1
  for p in $(pgrep -f "(cadical|drat-trim) .*${REF600_DIR:-$PWD}/work/"); do kill -9 $p; done
  sleep 1
  rm -f "${REF600_DIR:-.}"/work/*
}
while true; do
  if grep -q "PIPELINE3 DONE" logs/pipeline.log; then
    for p in $(pgrep -f "(cadical|drat-trim) .*${REF600_DIR:-$PWD}/work/"); do kill -9 $p; done
    rm -f "${REF600_DIR:-.}"/work/*
    echo "$(date -u +%FT%TZ) watchdog: pipeline3 finished, cleaned work" >> logs/pipeline.log
    exit 0
  fi
  used=$(du -sk work | cut -f1)
  if [ "$used" -gt "$limit_kb" ]; then stop_all "work dir ${used} KB over limit"; exit 0; fi
  if [ "$(date +%s)" -gt "$deadline" ]; then stop_all "deadline reached"; exit 0; fi
  sleep 15
done
