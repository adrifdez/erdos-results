#!/bin/bash
cd ~/ref1194
J=64
while pgrep -u "$USER" -f "run_pieces" > /dev/null; do sleep 5; done
./run_pieces_v8.sh v78n 78 625 46 nonstrict 3 $J
./run_pieces28.sh s77s 77 987 73 strict 4 $J
./run_pieces28.sh s79s 79 625 46 strict 4 $J
echo MASTER6_DONE
