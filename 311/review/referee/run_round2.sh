#!/bin/bash
cd "$(dirname "$0")"
rm -f logs/claim2_summary.txt logs/regclaim_summary.txt logs/regpub_summary.txt
./run_list.sh claimed_values_233_285.txt claim2
./run_list.sh claimed_values.txt regclaim
./run_list.sh published_values.txt regpub
