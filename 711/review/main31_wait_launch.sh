#!/bin/bash
cd ~/jobs/ref711
while [ "$(ls main31/*.log.tmp 2>/dev/null | wc -l)" -gt 0 ]; do sleep 10; done
THREADS=5 ./main31b.sh
