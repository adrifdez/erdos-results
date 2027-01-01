#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p job/src
cp src/s388.cpp src/runge.gp src/summary.py job/src/
sha256sum src/s388.cpp src/runge.gp src/summary.py | sed 's#src/#job/src/#' | sha256sum -c -
