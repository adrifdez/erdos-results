#!/bin/bash
cd ~/jobs/ref711
mkdir -p main
CH=225225
for cfg in "29 69" "30 69" "29 68" "30 68"; do
  set -- $cfg
  for c in $(seq 0 47); do
    lo=$((c*CH)); hi=$(((c+1)*CH))
    printf "%s %s %02d %s %s\n" $1 $2 $c $lo $hi
  done
done > main/joblist.txt
run_one() {
  n=$1; t=$2; c=$3; lo=$4; hi=$5
  log=main/n${n}_t${t}_c${c}.log
  if [ -f $log ] && grep -q "secs=" $log; then return; fi
  ./crt711 $n $t $lo $hi -o main/n${n}_t${t}_c${c}.def > $log.tmp 2>&1 && mv $log.tmp $log
}
export -f run_one
cat main/joblist.txt | xargs -P ${THREADS:-6} -L 1 bash -c 'run_one "$@"' _
echo MAIN_DONE > main/done.txt
