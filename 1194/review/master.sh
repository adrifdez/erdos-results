#!/bin/bash
cd ~/ref1194
J=64
./run_pieces.sh c66s 66 403 33 strict 3 $J
./run_pieces.sh c67s 67 99 8 strict 3 $J
./run_pieces.sh c72n99 72 99 8 nonstrict 3 $J
./run_pieces.sh m72s 72 833 65 strict 3 $J
./run_pieces.sh m73s 73 881 67 strict 3 $J
./run_pieces.sh m74s 74 881 67 strict 3 $J
./run_pieces2.sh s72s 72 833 65 strict 3 $J
./run_pieces2.sh s73s 73 881 67 strict 3 $J
./run_pieces.sh c66n 66 403 33 nonstrict 3 $J
./run_pieces.sh c71n 71 99 8 nonstrict 3 $J
./run_pieces.sh m72n 72 833 65 nonstrict 3 $J
./run_pieces.sh m73n 73 881 67 nonstrict 3 $J
./run_pieces.sh m74n 74 881 67 nonstrict 3 $J
./run_pieces2.sh s74s 74 881 67 strict 3 $J
echo MASTER_DONE
