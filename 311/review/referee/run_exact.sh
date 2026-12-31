#!/bin/bash
values_file=$1
tag=$2
factor=$3
budget=$4
while read -r n value; do
  python3 stage1_exact.py "$n" "$value" "$factor" "$budget" > "logs/${tag}_${n}.log" 2>&1
  grep -h "^STAGE1EXACT\|Error" "logs/${tag}_${n}.log" | tail -1 >> "logs/${tag}_summary.txt"
done < "$values_file"
echo DONE >> "logs/${tag}_summary.txt"
