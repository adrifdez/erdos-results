#!/bin/sh
cd "$HOME/ref1189b"
D="nice -n 19 taskset -c 0-7 python3"
$D sat_driver.py inst/ctl_nocover_pair.txt sat/ctl/b3 --k 5 --par 1 --limit 1800 --break 3 > val/sat_break3.txt 2>&1
$D sat_driver.py inst/ctl_k26_del.txt sat/ctl/k26del --k 5 --par 1 --limit 1800 > val/sat_k26_del.txt 2>&1
echo done > val/sat_stream2.done
