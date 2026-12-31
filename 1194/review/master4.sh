#!/bin/bash
cd ~/ref1194
J=64
while pgrep -u "$USER" -f "run_pieces" > /dev/null; do sleep 10; done
./run_pieces.sh m78s 78 625 46 strict 3 $J
./run_pieces2.sh s75s 75 309 23 strict 3 $J
./run_pieces2.sh s76s 76 987 73 strict 3 $J
./run_pieces.sh m79s 79 625 46 strict 3 $J
./run_pieces_v.sh v75n 75 309 23 nonstrict 3 $J
./run_pieces_v.sh v76n 76 987 73 nonstrict 3 $J
./run_pieces_v.sh v78n 78 625 46 nonstrict 3 $J
./run_pieces2.sh s78s 78 625 46 strict 3 $J
./run_pieces_v.sh v77n 77 987 73 nonstrict 3 $J
./run_pieces2.sh s77s 77 987 73 strict 3 $J
./run_pieces2.sh s79s 79 625 46 strict 3 $J
echo MASTER4_DONE
