#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
R="taskset -c 0-7 nice -n 10"
$R ../decompose < "$1" > "$1.dec"
awk '$2 == "R" {print $1}' "$1.dec" > "$1.r"
awk '$2 != "R" {print $1}' "$1.dec" > "$1.i"
awk '$2 != "R" {print $2}' "$1.dec" | $R nauty-labelg -q | paste -d' ' - "$1.i" > "$1.j"
$R python3 -I ../src/recapture.py "$1"
