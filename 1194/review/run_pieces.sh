#!/bin/bash
tag=$1; n=$2; p=$3; q=$4; mode=$5; split=$6; jobs=$7; shift 7
extra="$*"
dir=$HOME/ref1194/runs/$tag
mkdir -p "$dir"
echo "start $(date +%s) $(date -Is)" >> "$dir/wall.log"
export dir n p q mode split jobs extra
seq 0 $((jobs-1)) | xargs -P 4 -I{} bash -c '
  j={}
  [ -f "$dir/piece_$j.done" ] && exit 0
  taskset -c 0-7 nice -n 5 "$HOME/ref1194/search" $n $p $q $mode $split $jobs $j -quiet $extra > "$dir/piece_$j.out" 2>&1
  grep -q "^RESULT" "$dir/piece_$j.out" && touch "$dir/piece_$j.done"
'
echo "end $(date +%s) $(date -Is)" >> "$dir/wall.log"
