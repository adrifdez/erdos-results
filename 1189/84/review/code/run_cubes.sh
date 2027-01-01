#!/bin/sh
dir=$1
par=$2
limit=$3
cd "$HOME/ref1189b"
ls "$dir"/cube*.cnf | sort -V | xargs -P "$par" -I{} sh -c 'f={}; s=$(date +%s.%N); r=$(timeout '"$limit"' nice -n 19 taskset -c 0-7 cadical -q "$f" | head -1); e=$(date +%s.%N); echo "$(basename $f) ${r:-TIMEOUT} $(echo "$e - $s" | bc)"' > "$dir/results.txt"
