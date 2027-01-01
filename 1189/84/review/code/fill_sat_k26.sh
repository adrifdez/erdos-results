#!/bin/sh
cd "$HOME/ref1189b"
part=$1
load() {
  a=$(ps -C solver3 -o pid= | wc -l)
  b=$(pgrep -f "sat_driver.py inst/ctl_k26_del_part" | wc -l)
  echo $((a + b))
}
sleep $((part * 45))
while [ "$(load)" -ge 8 ]; do sleep 30; done
nice -n 19 taskset -c 0-7 python3 sat_driver.py inst/ctl_k26_del_part$part.txt sat/ctl/k26del_p$part --k 5 --par 1 --limit 1800 > val/sat_k26_del_part$part.txt 2>&1
