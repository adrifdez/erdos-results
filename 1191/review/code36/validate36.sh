#!/bin/sh
cd "$(dirname "$0")"
python3 -I controls.py gs36 brute 6 9 > ctl_brute_gs36.out 2>&1
python3 -I controls.py gs36 published 6 21 30 > ctl_published_gs36.out 2>&1
./bigrun36.sh v28s_main 28 61 49 1 0 8 16 7
./simplerun36.sh v28s_simple 28 61 49 1 8 16 7 0 1
./bigrun36.sh v28s_m7 28 61 49 1 0 8 16 7 gs36_m7
./bigrun36.sh v29n_main 29 495 392 0 0 8 16 7
./simplerun36.sh v29n_simple 29 495 392 0 8 16 7 0 1
python3 -I aggregate.py runs/v28s_main 16 > agg_v28s_main.out
python3 -I aggregate.py runs/v29n_main 16 > agg_v29n_main.out
python3 -I aggregate.py runs/v28s_m7 16 > agg_v28s_m7.out
python3 -I compare36.py runs/v28s_main runs/v28s_simple 8 > cmp_v28s.out
python3 -I compare36.py runs/v29n_main runs/v29n_simple 8 > cmp_v29n.out
python3 -I compare36.py runs/v28s_m7 runs/v28s_simple 8 > cmp_v28s_m7.out
echo VALIDATION_DONE > validate.done
