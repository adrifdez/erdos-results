#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
R="taskset -c 0-7 nice -n 10"
sample="$1"; count="$2"
shuf -n "$count" --random-source=<(yes referee) "$sample" > s2.can
$R ../decompose second < s2.can > s2.dec
awk '$2 != "R" {print $1}' s2.dec > s2.i
awk '$2 != "R" {print $2}' s2.dec > s2.g
$R nauty-labelg -q < s2.g | paste -d' ' - s2.i | sort > s2.j
cut -d' ' -f1 s2.j | uniq -c | sort -rn | awk '{print $2}' > s2.bases
wc -l < s2.bases
