#!/bin/bash
set -u
n=$1
k=$2
pool=$3
tag=$4
cd ~/ref301/work
python3 ../src/gen_cnf.py $n $k $pool $tag.cnf > $tag.gen
rm -f $tag.fifo
mkfifo $tag.fifo
../lratcheck $tag.cnf $tag.fifo > $tag.check 2>&1 &
cpid=$!
start=$(date +%s)
cadical --lrat=true --binary=false $tag.cnf $tag.fifo > $tag.log 2>&1
echo "cadical_exit $?" >> $tag.log
wait $cpid
echo "check_exit $?" >> $tag.check
end=$(date +%s)
echo "wall $((end-start))" >> $tag.log
rm -f $tag.fifo
