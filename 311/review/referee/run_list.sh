#!/bin/bash
values_file=$1
tag=$2
while read -r n value; do
  ./delta311 "$n" "$value" 2 44 6 > "logs/${tag}_${n}.log" 2>&1
  grep -h "^RESULT\|^FATAL" "logs/${tag}_${n}.log" | tail -1 >> "logs/${tag}_summary.txt"
done < "$values_file"
echo DONE >> "logs/${tag}_summary.txt"
