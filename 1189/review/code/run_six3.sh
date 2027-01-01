#!/bin/sh
cd $HOME/work1189
i=0
while read -r line; do
  echo "$line" | nice -n 19 taskset -c 0-7 ./solver3 --progress=5000000 > out/six3_$i.txt 2> out/six3_$i.err &
  i=$((i+1))
done < six_sets.txt
wait
