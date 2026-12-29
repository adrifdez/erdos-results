#!/usr/bin/env bash
set -u
cd "$(dirname "$0")"
work="${CONTROLS_WORK:-work/controls}"
rm -rf "$work"
mkdir -p "$work"
worst() { sort -k2,2n "$1/summary.txt" | tail -1 | cut -d' ' -f1; }
finest() { sort -k3,3n "$1/summary.txt" | tail -1 | cut -d' ' -f1; }
status=0
w5=$(worst out/n5)
python3 controls.py bin directory out/n5 5 "$w5" "$work/n5" 1 || status=1
w6=$(worst out/n6)
python3 controls.py bin file "out/n6/r$w6.txt" "$w6" "$work/n6_worst" 1 || status=1
f6=$(finest out/n6)
if [ "$f6" != "$w6" ]; then
  python3 controls.py bin file "out/n6/r$f6.txt" "$f6" "$work/n6_finest" 0 || status=1
fi
if [ "$status" = 0 ]; then echo "controls: all PASS"; else echo "controls: some FAIL"; fi
exit "$status"
