#!/bin/bash
tag=$1
self=$$
parent=$PPID
for pid in $(pgrep -f -- "--tag $tag( |\$)"); do
  [ "$pid" != "$self" ] && [ "$pid" != "$parent" ] && kill "$pid"
done
sleep 1
for pid in $(pgrep -f -- "ref600n17/work/$tag/"); do
  [ "$pid" != "$self" ] && [ "$pid" != "$parent" ] && kill "$pid"
done
sleep 1
rm -f "$HOME/jobs/ref600n17/work/$tag/"*
echo "remaining: $(pgrep -f -- "ref600n17/work/$tag/|--tag $tag( |\$)" | grep -v -e "^$self\$" -e "^$parent\$" | wc -l)"
