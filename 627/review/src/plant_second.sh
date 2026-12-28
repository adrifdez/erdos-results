#!/usr/bin/env bash
export LC_ALL=C
here="$PWD"
head -40 ../../scratch627/r44_14.g6 > ram40.g6
export WORKERS=2 BASE_SLICES=5 RAMSEY_SLICES=2 EXPECTED_BASES=10 EXPECTED_RAMSEY=40 RAMSEY_LIST="$here/ram40.g6"
go() { BASE_LIST="$2" RUN_DIR="$here/r2" taskset -c 0-7 nice -n 10 bash ../second/run.sh > s.log 2>&1; echo "$1: exit $? | $(tail -1 s.log)"; }
rm -rf r2; go baseline "$here/bases10.g6"; cp r2/maximal18.g6 base2
cmp <(nauty-labelg -q base2) <(cat base_all) && echo "both programs give the same list"
rm r2/found/base_00001.g6 r2/maximal18.g6; go "missing output, log present" "$here/bases10.g6"; wc -l < r2/maximal18.g6
rm -rf r2; go again "$here/bases10.g6" > /dev/null; f=r2/found/base_00002.g6; head -c $(($(stat -c %s "$f") / 2)) "$f" > x; cp x "$f"; go "truncated output, log present" "$here/bases10.g6"; wc -l < r2/maximal18.g6
rm -rf r2; rm -f r2/done/base_00003.log; go again "$here/bases10.g6" > /dev/null; rm r2/done/base_00003.log r2/found/base_00003.g6; go "slice removed, then resumed" "$here/bases10.g6"; wc -l < r2/maximal18.g6
head -9 bases10.g6 > nine.g6; rm -rf r2; go "one base lost" "$here/nine.g6"
{ head -9 bases10.g6; echo 'I?`Ihd'; } > short.g6; rm -rf r2; go "short graph6 line" "$here/short.g6"
{ cat bases10.g6; head -1 bases10.g6; } > eleven.g6; rm -rf r2; go "duplicated base" "$here/eleven.g6"
{ head -9 bases10.g6; head -1 bases10.g6; } > swapped.g6; rm -rf r2; go "one base replaced by a duplicate" "$here/swapped.g6"; wc -l < r2/maximal18.g6
rm -rf r2
