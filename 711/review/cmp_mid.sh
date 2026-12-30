#!/bin/bash
cd ~/jobs/ref711
for t in 36 37 38 39; do for f in 0 1 2 3 4; do ./crt711 19 $t 0 999999999999 -f $f; done; done
./crt711 19 38 0 999999999999 -o crt_n19_t38.txt
./crt711 20 41 0 999999999999
./crt711 21 40 0 999999999999
./crt711 22 46 0 999999999999
