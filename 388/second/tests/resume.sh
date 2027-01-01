#!/bin/bash
set -uo pipefail
cd "$(dirname "$0")/.."
export THREADS=${THREADS:-4}
R=$PWD/tests/out/resume
rm -rf "$R"; mkdir -p "$R"
launch() {
  setsid env K=48 X1=18000000000000 OUTDIR=$R/run job/run.sh >> "$R/run.log" 2>&1 < /dev/null &
  echo $!
}
count() { ls "$R/run/$1" 2>/dev/null | grep -c "^$2_.*\.txt$"; }
pid=$(launch)
while [ "$(count x chunk)" -lt 300 ]; do sleep 1; done
kill -TERM -- -"$pid"; sleep 2
echo "killed during the sieve: $(count x chunk) of 1024 chunks, $(count l block) of 123 blocks written" | tee -a "$R/RESULTS.txt"
python3 src/summary.py --params $R/run/params.txt --proof-log $R/run/proof_log.txt --xdir $R/run/x --ldir $R/run/l --out $R/partial1.txt > /dev/null 2>&1
echo "summary after first kill: $(tail -n 1 $R/partial1.txt 2>/dev/null || echo 'no l plan yet (l loop not started)')" | tee -a "$R/RESULTS.txt"
pid=$(launch)
while [ "$(count l block)" -lt 40 ]; do sleep 1; done
kill -TERM -- -"$pid"; sleep 2
echo "killed during the l loop: $(count x chunk) of 1024 chunks, $(count l block) of 123 blocks written" | tee -a "$R/RESULTS.txt"
python3 src/summary.py --params $R/run/params.txt --proof-log $R/run/proof_log.txt --xdir $R/run/x --ldir $R/run/l --out $R/partial2.txt > /dev/null 2>&1
echo "summary after second kill: $(tail -n 1 $R/partial2.txt) ($(grep -c 'missing l block' $R/partial2.txt) missing blocks listed)" | tee -a "$R/RESULTS.txt"
env K=48 X1=18000000000000 OUTDIR=$R/run job/run.sh >> "$R/run.log" 2>&1 < /dev/null
grep -h "chunks \[\|blocks \[" $R/run/sieve.log $R/run/lloop.log | tee -a "$R/RESULTS.txt"
if diff <(grep -v "CPU seconds" $R/run/summary.txt) <(grep -v "CPU seconds" tests/out/full/run_k48/summary.txt) > $R/diff.txt; then
  echo "PASS resumed summary equals the uninterrupted k=48 summary (CPU-time lines excluded): $(tail -n 1 $R/run/summary.txt)" | tee -a "$R/RESULTS.txt"
else
  echo "FAIL resumed summary differs" | tee -a "$R/RESULTS.txt"
fi
