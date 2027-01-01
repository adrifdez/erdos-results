#!/bin/sh
cd "$HOME/work1189"
for f in random_instances random_instances2; do
  nice -n 19 taskset -c 0-7 ./brute < $f.txt > out/brute_$f.txt 2>&1 &
  nice -n 19 taskset -c 0-7 ./solver2 < $f.txt > out/solver2_$f.txt 2>&1 &
  nice -n 19 taskset -c 0-7 ./solver2 --notreesym --norowsym < $f.txt > out/solver2nosym_$f.txt 2>&1 &
  wait
done
