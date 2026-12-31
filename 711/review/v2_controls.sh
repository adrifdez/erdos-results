#!/bin/bash
cd ~/jobs/ref711
tr '\n' '\0' < controls2.txt | xargs -0 -P 6 -I{} bash -c '{}'
echo V2_CONTROLS_DONE > v2_controls_done.txt
