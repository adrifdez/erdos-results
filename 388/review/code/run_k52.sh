#!/bin/bash
cd "$(dirname "$0")/.."
while [ -n "${WAIT_FOR_FILE:-}" ] && [ ! -f "$WAIT_FOR_FILE" ]; do sleep 60; done
echo "$(date '+%F %T') wait done"
while [ -n "$(pgrep -u "$USER" -f 'code/driver.py 48 ')" ]; do sleep 60; done
echo "$(date '+%F %T') starting k=52 full run on cores 0-7"
start=$(date +%s)
nice -n 19 taskset -c 0-7 python3 code/driver.py 52 20000000000000 --threads 8 --sieve1 --sieve2 --lloop1 --lloop2 --s1chunks 64 --s2chunks 64 --lchunks 64 > logs/run_k52_driver.out 2>&1
echo "$(date '+%F %T') k=52 driver exit $? after $(( $(date +%s) - start )) s"
echo RUN_K52_DONE
