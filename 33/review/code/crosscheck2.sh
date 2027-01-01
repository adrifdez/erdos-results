#!/bin/bash
cd ~/ref33/code
while pgrep -f crosscheck.sh > /dev/null; do sleep 10; done
run() { echo "== $*"; taskset -c 8-15 nice -n 19 ./bb "$@" 2>&1 | grep -v "^progress"; }
run 281 29 8 8 - x
run 294 30 8 8 - x
run 318 31 8 8 - x
run 294 30 8 8 ../data/table_upto29.txt xT
echo done
