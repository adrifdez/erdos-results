#!/bin/bash
cd ~/jobs/ref711
run_one() {
  lo=$1; hi=$2
  log=main31/a_${lo}_${hi}.log
  if [ -f $log ] && grep -q "secs=" $log; then return; fi
  mkdir main31/claim_${lo} 2>/dev/null || return
  ./crt711 31 74 $lo $hi -o main31/a_${lo}_${hi}.def > $log.tmp 2>&1 && mv $log.tmp $log
}
export -f run_one
cat main31/joblist.txt | xargs -P ${THREADS:-5} -L 1 bash -c 'run_one "$@"' _
echo MAIN31B_DONE_$$ >> main31/doneb.txt
