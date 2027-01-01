#!/bin/sh
cd "$HOME/ref1189b"
mkdir -p out/del
par=$1
shift
for i in "$@"; do echo "$i"; done | xargs -P "$par" -I{} sh -c 'i={}; sed -n "${i}p" inst/deletion_sets.txt > out/del/set$i.txt; nice -n 19 taskset -c 0-7 ./solver3 --progress=1000000 < out/del/set$i.txt > out/del/s3_$i.txt 2> out/del/s3_$i.err'
