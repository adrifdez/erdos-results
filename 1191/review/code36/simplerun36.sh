#!/bin/sh
set -e
cd "$(dirname "$0")"
tag=$1; n=$2; num=$3; den=$4; strict=$5; split=$6; parts=$7; procs=$8; first_part=$9; step=${10}
mkdir -p "runs/$tag"
seq "$first_part" "$step" $((parts - 1)) | while read -r p; do
  f="runs/$tag/part_$(printf %04d "$p").out"
  if [ -f "$f" ] && grep -q "^SIMPLE" "$f"; then continue; fi
  echo "$p"
done | xargs -P "$procs" -I{} sh -c "exec nice -n 19 ./simple36 $n $num $den $strict $split $parts {} 1 > runs/$tag/part_\$(printf %04d {}).out 2>&1"
echo "DONE $tag" > "runs/$tag/DONE"
