#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

threads=8
last_marks=${LAST_MARKS:-13}
mkdir -p logs out state summary validation

g++ -O3 -march=native -std=c++17 -Wall -Wextra -pthread -o sumset_extremal sumset_extremal.cpp

echo "start $(date -u +%FT%TZ)" >> logs/progress.log
./sumset_extremal --last-marks "$last_marks" --report-from 10 --threads "$threads" \
  --state state --out out --summary summary --log logs/cells.log >> logs/progress.log 2>&1
echo "search done $(date -u +%FT%TZ)" >> logs/progress.log

python3 check_published.py out "$last_marks" | tee logs/check_published.log

./sumset_extremal --last-marks 9 --report-from 2 --through 40 --threads "$threads" \
  --state validation/state --out validation/out --summary validation/summary \
  --log validation/cells.log > /dev/null

run_brute() {
  python3 brute.py --cells "$2" --compare-dir "$3" > "logs/brute_$1.log" 2>&1
}

pids=()
run_brute k2-7 "2:1-30,3:2-30,4:3-30,5:4-30,6:5-30,7:6-30" validation/out & pids+=($!)
run_brute k8 "8:7-40" validation/out & pids+=($!)
run_brute k9 "9:8-38" validation/out & pids+=($!)
run_brute k10 "10:9-32" out & pids+=($!)
run_brute k11 "11:10-31" out & pids+=($!)
run_brute k12 "12:11-30" out & pids+=($!)
if [ "$last_marks" -ge 13 ]; then
  run_brute k13 "13:12-29" out & pids+=($!)
fi

status=0
for pid in "${pids[@]}"; do
  wait "$pid" || status=1
done
grep -H summary logs/brute_*.log | tee logs/brute_summary.log
echo "finished status=$status $(date -u +%FT%TZ)" >> logs/progress.log
exit "$status"
