#!/bin/sh
cd "$HOME/ref1189b"
mkdir -p val
S3="nice -n 19 taskset -c 0-7 ./solver3"
head -2 inst/ctl_full.txt > inst/ctl_k26_k27_full.txt
tail -1 inst/ctl_full.txt > inst/ctl_S_full.txt
$S3 < inst/val_small.txt > val/s3_small.txt 2>/dev/null
$S3 < inst/val_medium.txt > val/s3_medium.txt 2>/dev/null
$S3 --nopareto < inst/val_medium.txt > val/s3_medium_nopareto.txt 2>/dev/null
$S3 < inst/ctl_full.txt > val/s3_ctl_full.txt 2>/dev/null
for b in 1 2 3 4 5; do
  $S3 --break=$b < inst/ctl_k26_k27_full.txt > val/s3_break$b.txt 2>/dev/null
done
$S3 < inst/ctl_k26_del.txt > val/s3_k26_del.txt 2>/dev/null
$S3 < inst/ctl_k27_del.txt > val/s3_k27_del.txt 2>/dev/null
timeout 1800 $S3 --notreesym --norowsym --norowmemo < inst/val_medium.txt > val/s3_medium_nosym.txt 2>/dev/null
echo done > val/s3_validation.done
