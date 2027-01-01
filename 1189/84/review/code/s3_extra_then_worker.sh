#!/bin/sh
cd "$HOME/ref1189b"
S3="nice -n 19 taskset -c 0-7 ./solver3"
$S3 < inst/ctl_S_plus.txt > val/s3_ctl_S_plus.txt 2>/dev/null
for b in 1 2 3 4 5; do
  $S3 --break=$b < inst/ctl_k26_k27_full.txt > val/s3_break$b.txt 2>/dev/null
done
$S3 < inst/ctl_k26_del.txt > val/s3_k26_del.txt 2>/dev/null
$S3 < inst/ctl_k27_del.txt > val/s3_k27_del.txt 2>/dev/null
for b in 2 3; do
  timeout 1800 $S3 --break=$b < inst/ctl_S_full.txt > val/s3_break${b}_S.txt 2>/dev/null
done
echo done > val/s3_validation2.done
./s3_worker.sh "$@"
