#!/bin/sh
cd "$HOME/ref1189b"
mkdir -p val sat/ctl
D="nice -n 19 taskset -c 0-7 python3 sat_driver.py"
par=${1:-2}
$D inst/ctl_full.txt sat/ctl/full --k 5 --par $par --limit 3600 > val/sat_ctl_full.txt 2>&1
$D inst/ctl_nocover_pair.txt sat/ctl/b3 --k 5 --par $par --limit 3600 --break 3 > val/sat_break3.txt 2>&1
head -2 inst/ctl_full.txt > inst/ctl_k26_k27_full.txt
$D inst/ctl_k26_k27_full.txt sat/ctl/b1 --k 5 --par $par --limit 3600 --break 1 > val/sat_break1.txt 2>&1
$D inst/ctl_k26_k27_full.txt sat/ctl/b2 --k 5 --par $par --limit 3600 --break 2 > val/sat_break2.txt 2>&1
$D inst/ctl_k26_del.txt sat/ctl/k26del --k 5 --par $par --limit 3600 > val/sat_k26_del.txt 2>&1
$D inst/ctl_k27_del_subset3.txt sat/ctl/k27del --k 5 --par $par --limit 3600 > val/sat_k27_del_subset.txt 2>&1
tail -1 inst/ctl_full.txt > inst/ctl_S_full.txt
$D inst/ctl_S_full.txt sat/ctl/b1S --k 5 --par $par --limit 3600 --break 1 > val/sat_break1_S.txt 2>&1
echo done > val/sat_controls.done
