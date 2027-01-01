#!/bin/sh
cd "$HOME/ref1189b"
D="nice -n 19 taskset -c 0-7 python3"
$D sat_one_cube.py "$(cat inst/ctl_S_full.txt)" 71 sat/ctl/one > val/sat_S_full_cube71.txt 2>&1
$D sat_driver.py inst/ctl_k26_k27_full.txt sat/ctl/b1 --k 5 --par 1 --limit 1800 --break 1 > val/sat_break1.txt 2>&1
head -1 inst/ctl_k26_k27_full.txt > inst/ctl_k26_full.txt
$D sat_driver.py inst/ctl_k26_full.txt sat/ctl/b2 --k 5 --par 1 --limit 1800 --break 2 > val/sat_break2_k26.txt 2>&1
echo done > val/sat_stream1.done
