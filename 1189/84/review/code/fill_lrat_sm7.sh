#!/bin/sh
cd "$HOME/ref1189b"
part=$1
load() {
  a=$(ps -C solver3 -o pid= | wc -l)
  b=$(pgrep -f "sat_driver.py inst/ctl_k26_del_part" | wc -l)
  c=$(pgrep -f "lrat_seq.sh sat/lrat/Sm7" | wc -l)
  echo $((a + b + c))
}
count() { grep -c "result=" "$1" 2>/dev/null || echo 0; }
while [ "$(count val/sat_k26_del_part1.txt)" -lt 13 ] || [ "$(count val/sat_k26_del_part2.txt)" -lt 9 ]; do sleep 30; done
sleep $((part * 20))
while [ "$(load)" -ge 8 ]; do sleep 30; done
./lrat_seq.sh sat/lrat/Sm7 $(seq $part 2 75) > val/lrat_Sm7_all_part$part.txt 2>&1
