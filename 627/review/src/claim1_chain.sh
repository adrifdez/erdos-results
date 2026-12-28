set -euo pipefail
export LC_ALL=C
R="taskset -c 0-7 nice -n 10"
canon() { nauty-labelg -q | sort -u; }
$R nauty-geng -q 8 | $R ../props omega 4 amax 3 chi 5 2> /dev/null | canon > L8
$R nauty-geng -tq 11 | nauty-complg -q | $R ../props omega 4 amax 2 chi 6 2> /dev/null | canon > A2_11
{ $R ../grow 3 6 3 4 any < L8 2> /dev/null; cat A2_11; } | canon > L11
$R ../grow 3 7 3 4 any < L11 2> /dev/null | canon > L14
$R ../grow 3 8 3 4 maximal < L14 | canon > L17
wc -l L8 A2_11 L11 L14 L17
$R nauty-geng -tq 13 0:26 | nauty-complg -q | $R ../props omega 4 amax 2 chi 7 | canon > P13
wc -l P13
$R ../grow 4 8 17 4 maximal < P13 | canon > P17
$R ../grow 3 7 17 4 maximal <<< "$(cat c5c5.g6)" | canon > C13
$R ../grow 3 7 17 4 any <<< "$(cat c5c5.g6)" | canon > C13any
wc -l P17 C13 C13any
