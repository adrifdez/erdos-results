#!/bin/bash
cd ~/ref33/code
run() { echo "== $*"; taskset -c 8-15 nice -n 19 ./bb "$@" 2>&1 | grep -v "^progress"; }
run 259 28 8 8 - x
run 259 28 8 8 ../data/known_values.txt xT
run 259 28 8 8 ../data/known_values.txt xO
run 259 28 8 8 ../data/known_values.txt xF
run 259 28 8 10 ../data/known_values.txt x
echo done
