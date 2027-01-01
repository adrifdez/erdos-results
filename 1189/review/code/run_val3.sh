#!/bin/sh
cd $HOME/work1189
cat random_instances.txt random_instances2.txt random_medium_all.txt > val_all.txt
nice -n 19 taskset -c 0-7 ./solver3 < val_all.txt > out/solver3_val.txt 2>/dev/null &
nice -n 19 taskset -c 0-7 ./solver3 --notreesym --norowsym --norowmemo < random_medium_all.txt > out/solver3nosym_medium.txt 2>/dev/null &
wait
