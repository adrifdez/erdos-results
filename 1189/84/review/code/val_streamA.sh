#!/bin/sh
cd "$HOME/ref1189b"
S3="nice -n 19 taskset -c 0-7 ./solver3"
for b in 2 3 4 5 1; do
  $S3 --break=$b < inst/ctl_k26_k27_full.txt > val/s3_break$b.txt 2>/dev/null
done
$S3 < inst/ctl_k26_del.txt > val/s3_k26_del.txt 2>/dev/null
echo done > val/streamA.done
