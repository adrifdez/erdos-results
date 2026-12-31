#!/bin/sh
set -e
cd "$(dirname "$0")"
tag=$1; n=$2; num=$3; den=$4; strict=$5; first=$6; split=$7; parts=$8; procs=$9; binary=${10:-gs36}
mkdir -p "runs/$tag"
seq 0 $((parts - 1)) | while read -r p; do
  f="runs/$tag/part_$(printf %04d "$p").out"
  if [ -f "$f" ] && grep -q "complete=1" "$f"; then continue; fi
  echo "$p"
done | xargs -P "$procs" -I{} sh -c "exec nice -n 19 ./$binary $n $num $den $strict $first $split $parts {} 1 1000000 1 > runs/$tag/part_\$(printf %04d {}).out 2>&1"
echo "DONE $tag" > "runs/$tag/DONE"
