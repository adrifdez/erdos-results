#!/bin/sh
cd "$(dirname "$0")"
workers=${1:-6}
for b in gs gs_m1 gs_m2 gs_m3 gs_m4 gs_m5 gs_m6; do
  python3 -I controls.py $b brute $workers 6
  python3 -I controls.py $b published $workers 21 27
  case $b in
    gs_m3|gs_m4) echo "$b split skipped: accepts non-Golomb rulers, full count does not terminate in reasonable time" ;;
    *) python3 -I controls.py $b split $workers 26 206/169 0 8 8 ;;
  esac
done
