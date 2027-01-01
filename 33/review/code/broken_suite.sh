#!/bin/bash
cd ~/ref33/code
for spec in "b1:xb1" "b2:xPb2" "b3:xb3" "b4:xb4" "b5:xb5" "b6:xMb6" "b7:xb7" "b8:xb8"; do
    name=${spec%%:*}
    flags=${spec#*:}
    timeout 1800 nice -n 19 taskset -c 8-15 python3 validate.py broken "$flags" 8 24 > ../logs/broken_$name.txt 2>&1
    echo "$name flags=$flags $(tail -1 ../logs/broken_$name.txt) first_failures: $(grep '^FAIL' ../logs/broken_$name.txt | head -3 | cut -c1-90 | tr '\n' ';')"
done > ../logs/broken_summary.txt
echo done >> ../logs/broken_summary.txt
