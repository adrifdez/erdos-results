#!/bin/bash
cd ~/jobs/ref711
./cmp_small.sh 17 3 $(seq 26 35) > cmp_17.txt 2>&1 &
./cmp_small.sh 18 3 $(seq 27 36) > cmp_18.txt 2>&1 &
./cmp_mid.sh > cmp_19.txt 2>&1 &
./broken.sh > broken.txt 2>&1 &
wait
echo PHASE3_DONE > phase3_done.txt
