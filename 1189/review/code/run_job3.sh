#!/bin/sh
cd "$HOME/work1189"
flags=$(echo "$1" | cut -d'|' -f1)
inst=$(echo "$1" | cut -d'|' -f2)
tag=$(echo "$1" | cut -d'|' -f3)
echo "$inst" | nice -n 19 taskset -c 0-7 ./solver3 $flags > out/ctl3/$tag.txt 2> out/ctl3/$tag.err
