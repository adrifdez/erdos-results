#!/bin/bash
cd ~/ref1194
J=64
until grep -q PROBE_DONE sparsity_probe.txt 2>/dev/null; do sleep 20; done
./run_pieces.sh m75s 75 309 23 strict 3 $J
./run_pieces.sh m76s 76 987 73 strict 3 $J
./run_pieces.sh m77s 77 987 73 strict 3 $J
./run_pieces2.sh s75s 75 309 23 strict 3 $J
./run_pieces2.sh s76s 76 987 73 strict 3 $J
./run_pieces_v.sh v75n 75 309 23 nonstrict 3 $J
./run_pieces_v.sh v76n 76 987 73 nonstrict 3 $J
./run_pieces_v.sh v77n 77 987 73 nonstrict 3 $J
./run_pieces2.sh s77s 77 987 73 strict 3 $J
./run_pieces2.sh s75n 75 309 23 nonstrict 3 $J
./run_pieces2.sh s76n 76 987 73 nonstrict 3 $J
echo MASTER3_DONE
