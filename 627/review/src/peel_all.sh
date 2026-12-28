set -euo pipefail
export LC_ALL=C
R="taskset -c 0-7 nice -n 10"
nauty-labelg -q "$1" | sort -u > p.seen; cp p.seen p.layer
while [ -s p.layer ]; do
  $R ../peel "$2" "$3" < p.layer | nauty-labelg -q | sort -u > p.next
  comm -13 p.seen p.next > p.layer
  sort -u p.seen p.layer > p.new; mv p.new p.seen
done
mv p.seen "$4"
