#!/bin/bash
cd ~/jobs/ref711
mkdir -p main31
LP=10810800
CH=27027
HALF=$((LP/2))
{
  printf "%s %s\n" $((LP-72)) $LP
  for k in $(seq 0 199); do printf "%s %s\n" $((k*CH)) $(((k+1)*CH)); done
  for k in $(seq 0 199); do lo=$((HALF+k*CH)); hi=$((HALF+(k+1)*CH)); [ $hi -gt $((LP-72)) ] && hi=$((LP-72)); printf "%s %s\n" $lo $hi; done
} > main31/joblist.txt
run_one() {
  lo=$1; hi=$2
  log=main31/a_${lo}_${hi}.log
  if [ -f $log ] && grep -q "secs=" $log; then return; fi
  ./crt711 31 74 $lo $hi -o main31/a_${lo}_${hi}.def > $log.tmp 2>&1 && mv $log.tmp $log
}
export -f run_one
cat main31/joblist.txt | xargs -P ${THREADS:-5} -L 1 bash -c 'run_one "$@"' _
echo MAIN31_DONE > main31/done.txt
