#!/bin/bash
set -u
n=$1
tag=$(printf "n%03d" "$n")
start=$(date +%s)
if ! bin/solver row "$n" out 2>> "logs/$tag.log"; then
  echo "$tag solver failed" >> logs/errors.txt
  exit 0
fi
echo "$tag solved in $(( $(date +%s) - start )) s" >> "logs/$tag.log"
for claim in out/"$tag"_r*.txt; do
  name=$(basename "$claim" .txt)
  [ -f "check/$name.txt" ] && continue
  begin=$(date +%s)
  python3 -I check983.py --workdir "work/$name" --drat-trim "$DRAT_TRIM" "$claim" > "check/$name.tmp" 2>&1
  echo "checked in $(( $(date +%s) - begin )) s" >> "check/$name.tmp"
  mv "check/$name.tmp" "check/$name.txt"
  rm -rf "work/$name"
done
