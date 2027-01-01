#!/bin/sh
cd "$HOME/ref1189b"
tag=$1
pid=$(pgrep -f "sat_driver.py inst/sat_more_$tag.txt")
while [ "$(grep -c result= val/sat_more_$tag.txt)" -lt 1 ]; do sleep 5; done
kill -STOP $pid
kids=$(ps --ppid $pid -o pid=)
[ -n "$kids" ] && kill $kids
kill -9 $pid
rm -rf sat/more_$tag/i1
echo "stopped $pid $kids" > val/stop_sat_more_$tag.txt
