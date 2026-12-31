#!/bin/bash
cd ~/ref1194
s() { taskset -c 0-7 nice -n 5 ./search "$@" -quiet | grep RESULT | grep -o "N=[0-9]* R=[^ ]* mode=[a-z]*\|found=[0-9]* recheck_failures=[0-9]* nodes=[0-9]*" | tr "\n" " "; }
t() { taskset -c 0-7 nice -n 5 ./search2 "$@" | grep RESULT2 | grep -o "N=[0-9]* R=[^ ]* mode=[a-z]*\|broken=[0-9]* cores=[0-9]* nodes=[0-9]*" | tr "\n" " "; }
for c in "35 86 11" "50 421 47" "60 11 1"; do
  set -- $c
  echo "== N=$1 R=$2/$3"
  echo "correct strict      : $(s $1 $2 $3 strict)"
  echo "correct nonstrict   : $(s $1 $2 $3 nonstrict)"
  for b in 1 2 3 4 5; do
    echo "broken=$b strict    : $(s $1 $2 $3 strict -broken $b)"
    echo "broken=$b nonstrict : $(s $1 $2 $3 nonstrict -broken $b)"
  done
  echo "search2 strict      : $(t $1 $2 $3 strict)"
  echo "search2 nonstrict   : $(t $1 $2 $3 nonstrict)"
  echo "search2 broken3 strict   : $(t $1 $2 $3 strict -broken 3)"
  echo "search2 broken4 nonstrict: $(t $1 $2 $3 nonstrict -broken 4)"
done
echo "== thresholds just above the published value (must find)"
echo "$(s 35 86001 11000 strict)"
echo "$(s 50 42101 4700 strict)"
echo "$(s 60 11001 1000 strict)"
echo "$(t 60 11001 1000 strict)"
echo "== thresholds just below the published value with nonstrict bound (must not find)"
echo "$(s 35 85999 11000 nonstrict)"
echo "$(s 50 42099 4700 nonstrict)"
echo "$(s 60 10999 1000 nonstrict)"
echo "$(t 60 10999 1000 nonstrict)"
