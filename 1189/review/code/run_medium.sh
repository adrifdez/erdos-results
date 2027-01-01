#!/bin/sh
cd "$HOME/work1189"
cat random_medium.txt random_medium2.txt > random_medium_all.txt
nice -n 19 taskset -c 0-7 ./ref_dfs < random_medium_all.txt > out/ref_medium.txt 2>&1 &
nice -n 19 taskset -c 0-7 ./solver2 < random_medium_all.txt > out/solver2_medium.txt 2>&1 &
wait
nice -n 19 taskset -c 0-7 ./solver2 --notreesym --norowsym < random_medium_all.txt > out/solver2nosym_medium.txt 2>&1 &
wait
