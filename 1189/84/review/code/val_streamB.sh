#!/bin/sh
cd "$HOME/ref1189b"
S3="nice -n 19 taskset -c 0-7 ./solver3"
$S3 < inst/ctl_k27_del.txt > val/s3_k27_del.txt 2>/dev/null
echo done > val/streamB.done
