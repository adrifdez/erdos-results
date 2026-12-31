#!/bin/bash
cd ~/ref1194
J=64
until grep -q MASTER_DONE master.log; do sleep 30; done
./run_pieces_v.sh v72n 72 833 65 nonstrict 3 $J
./run_pieces_v.sh v73n 73 881 67 nonstrict 3 $J
./run_pieces2.sh s72n 72 833 65 nonstrict 3 $J
./run_pieces2.sh s73n 73 881 67 nonstrict 3 $J
./run_pieces.sh x72s 72 833 65 strict 3 $J -smallest
./run_pieces.sh x73s 73 881 67 strict 3 $J -smallest
./run_pieces.sh b72s 72 833 65 strict 3 $J -broken 5
./run_pieces2.sh s66n 66 403 33 nonstrict 3 $J
./run_pieces2.sh s71n 71 99 8 nonstrict 3 $J
./run_pieces2.sh s67s 67 99 8 strict 3 $J
./run_pieces2.sh s72n99 72 99 8 nonstrict 3 $J
echo MASTER2_DONE
