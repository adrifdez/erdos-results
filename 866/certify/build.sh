#!/usr/bin/env bash
set -euo pipefail
tools="${TOOLS:?set TOOLS to the folder that holds cadical and drat-trim}"
g++ -O3 -march=native -std=c++20 -Wall -Wextra -I "$tools/cadical/src" -o cegar cegar.cpp "$tools/cadical/build/libcadical.a"
