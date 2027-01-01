#!/bin/sh
cd "$HOME/ref1189b"
driver=$1
count=$2
next=$3
while [ "$(wc -l < out/sat_del2.txt)" -lt "$count" ]; do sleep 20; done
kill "$driver"
sleep 1
for p in $(ps -C cadical -o pid=); do
  case "$(ps -o args= -p $p)" in *"sat/del2/i$next/"*) kill "$p";; esac
done
sleep 1
rm -rf "sat/del2/i$next"
L="12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27"
(setsid nohup ./s3_worker.sh $L < /dev/null > out/worker4.log 2>&1 &)
(setsid nohup ./s3_extra_then_worker.sh $L < /dev/null > out/worker5.log 2>&1 &)
./run_sat_controls.sh 2
