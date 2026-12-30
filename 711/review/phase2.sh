#!/bin/bash
cd ~/jobs/ref711
while [ ! -f main/done.txt ]; do sleep 20; done
mkdir -p split3; cat phase2b.txt | xargs -P ${THREADS:-6} -I{} bash -c "{}"
echo PHASE2_DONE > phase2_done.txt
