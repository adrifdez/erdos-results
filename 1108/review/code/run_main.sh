#!/bin/bash
set -u
cd "$(dirname "$0")"
TH=${TH:-8}
for spec in ${SPECS:-"33:16 34:16 35:17 36:17"}; do
  n=${spec%%:*}
  a=${spec##*:}
  if grep -q "^SUMMARY N=$n partial=0" "main_$n.log" 2>/dev/null; then
    continue
  fi
  /usr/bin/time -v nice -n 19 ./ref1108_b0 N="$n" a="$a" threads="$TH" > "main_$n.log" 2> "main_$n.err"
done
