#!/bin/bash
cd "$(dirname "$0")/.."
python3 code/driver.py 48 18000000000000 --threads 2 --sieve1 --lloop1 --lloop2 --unrestricted --s1chunks 32 --lchunks 32 > /dev/null
echo "$(date '+%F %T') k48 part 1 exit $?"
python3 code/driver.py 48 18000000000000 --threads 2 --sieve1 --sieve2 --lloop1 --lloop2 --unrestricted --s1chunks 32 --s2chunks 32 --lchunks 32 > /dev/null
echo "$(date '+%F %T') k48 part 2 exit $?"
echo RUN_K48_DONE
