#!/bin/bash
cd "$(dirname "$0")"
for name in mutbase mutitem mutwindow; do
  g++ -O2 -march=native -fopenmp -o mutants/delta311_$name mutants/delta311_$name.cpp -lgmpxx -lgmp
done
for spec in 201 213 220 221 227; do
  value=$(grep "^$spec " published_values.txt claimed_values.txt -h | head -1 | cut -d' ' -f2)
  for name in mutbase mutitem mutwindow; do
    result=$(./mutants/delta311_$name $spec $value 2 44 5 2>&1 | grep -E "^RESULT|^FATAL" | sed 's/delta=[0-9]*\/[0-9]* //')
    echo "$name N=$spec: $result" >> logs/mutants_summary.txt
  done
  result=$(python3 mutants/stage1_exact_mutlayer.py $spec $value 2 40 2>&1 | grep -E "^STAGE1EXACT|Error")
  echo "mutlayer N=$spec: $result" >> logs/mutants_summary.txt
done
echo DONE >> logs/mutants_summary.txt
