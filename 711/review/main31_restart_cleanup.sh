#!/bin/bash
cd ~/jobs/ref711
for d in main31/claim_*; do
  lo=${d#main31/claim_}
  ls main31/a_${lo}_*.log >/dev/null 2>&1 || rmdir $d
done
