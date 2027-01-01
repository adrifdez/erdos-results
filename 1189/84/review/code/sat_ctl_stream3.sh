#!/bin/sh
cd "$HOME/ref1189b"
D="nice -n 19 taskset -c 0-7 python3"
$D sat_driver.py inst/ctl_k26_full.txt sat/ctl/b4 --k 5 --par 1 --limit 600 --break 4 > val/sat_break4_k26.txt 2>&1
head -1 inst/ctl_nocover_pair.txt > inst/ctl_k26_minus4.txt
$D sat_driver.py inst/ctl_k26_minus4.txt sat/ctl/b5 --k 5 --par 1 --limit 600 --break 5 > val/sat_break5_k26m4.txt 2>&1
echo done > val/sat_stream3.done
