#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
if [ $# -ge 3 ]; then
  N=$1 K=$2 E=$3
elif [ -f run.conf ]; then
  . ./run.conf
fi
N=${N:-16}
K=${K:-3}
E=${E:-65}
JOBS=${JOBS:-8}
RUN=${RUN:-runs/n${N}_k${K}_E${E}}
mkdir -p "$RUN"
python3 cases.py "$N" "$K" "$E" --cases-file "$RUN/cases.txt" --excluded-file "$RUN/excluded.txt" ${NO_LEMMAS:+--no-lemmas} --split-outer-up-to "${SPLIT_OUTER_UP_TO_D:-0}" ${SPLIT_INNER_UP_TO_D:+--split-inner-up-to "$SPLIT_INNER_UP_TO_D"}
sort -k4,4n -k5,5nr -k6,6nr "$RUN/cases.txt" > "$RUN/order.txt"
echo "$(date -u +%FT%TZ) start n=$N k=$K E=$E jobs=$JOBS" >> "$RUN/progress.log"
xargs -a "$RUN/order.txt" -P "$JOBS" -L 1 python3 solve_case.py "$RUN" >> "$RUN/progress.log" 2>&1 || true
python3 summarize.py "$RUN" "$N" "$K" "$E" | tee -a "$RUN/progress.log"
