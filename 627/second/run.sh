#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
root="$(cd "$(dirname "$0")" && pwd)"
cd "$root"
workers="${WORKERS:-28}"
base_slices="${BASE_SLICES:-7000}"
ramsey_slices="${RAMSEY_SLICES:-56}"
base_list="${BASE_LIST:-$root/lists/base10_a4.g6}"
ramsey_list="${RAMSEY_LIST:-$root/data/r44_14.g6}"
expected_bases="${EXPECTED_BASES:-694057}"
expected_ramsey="${EXPECTED_RAMSEY:-130816}"
export run_dir="${RUN_DIR:-$root/run18}"
export root base_slices ramsey_slices base_list ramsey_list

if [ "${1:-}" = "--slice" ]; then
  kind="$2"
  index="$3"
  name="${kind}_$(printf '%05d' "$index")"
  [ -e "$run_dir/done/$name.log" ] && exit 0
  rm -f "$run_dir/failed/$name"
  partial="$run_dir/partial/$name"
  fail() {
    mv -f "$partial.log" "$run_dir/failed/$name" 2> /dev/null || echo "no log" > "$run_dir/failed/$name"
    echo "SLICE FAILED: $name ($1)" >&2
    exit 1
  }
  if [ "$kind" = base ]; then
    awk -v n="$base_slices" -v r="$index" 'NR % n == r' "$base_list" > "$partial.in" || fail input
    nice "$root/bin/two_layer_search" < "$partial.in" > "$partial.raw" 2> "$partial.log" || fail search
    reads="$(awk '$1 == "bases" { print $2 }' "$partial.log")"
    emitted="$(awk '$1 == "bases" { print $NF }' "$partial.log")"
  else
    awk -v n="$ramsey_slices" -v r="$index" 'NR % n == r' "$ramsey_list" > "$partial.in" || fail input
    nice "$root/bin/extend_by_independent_set" --maximal --size 4 --min-chi 6 --max-alpha 4 \
      < "$partial.in" > "$partial.raw" 2> "$partial.log" || fail search
    reads="$(awk '$1 == "read" { print $2 }' "$partial.log")"
    emitted="$(awk '$1 == "read" { print $NF }' "$partial.log")"
  fi
  [ "$reads" = "$(wc -l < "$partial.in")" ] || fail "read count"
  [ "$emitted" = "$(wc -l < "$partial.raw")" ] || fail "output count"
  nauty-labelg -q "$partial.raw" > "$partial.canon" 2>> "$partial.log" || fail labelg
  [ "$emitted" = "$(wc -l < "$partial.canon")" ] || fail "canonical count"
  sort -u "$partial.canon" > "$partial.g6" || fail sort
  mv "$partial.g6" "$run_dir/found/$name.g6" || fail move
  mv "$partial.log" "$run_dir/done/$name.log" || fail move
  rm -f "$partial.in" "$partial.raw" "$partial.canon"
  exit 0
fi

mkdir -p "$run_dir"/{done,failed,found,partial}
exec 9> "$run_dir/lock"
flock -n 9 || { echo "another run.sh is using $run_dir" >&2; exit 1; }
[ "$(wc -l < "$base_list")" = "$expected_bases" ] || { echo "unexpected size of $base_list" >&2; exit 1; }
[ "$(wc -l < "$ramsey_list")" = "$expected_ramsey" ] || { echo "unexpected size of $ramsey_list" >&2; exit 1; }
settings="base_slices=$base_slices ramsey_slices=$ramsey_slices bases=$(md5sum < "$base_list") ramsey=$(md5sum < "$ramsey_list")"
if [ -e "$run_dir/settings" ]; then
  [ "$(cat "$run_dir/settings")" = "$settings" ] || { echo "settings differ from the ones $run_dir was started with" >&2; exit 1; }
else
  echo "$settings" > "$run_dir/settings"
fi

list_slices() {
  local index
  for ((index = 0; index < ramsey_slices; ++index)); do echo "ramsey $index"; done
  for ((index = 0; index < base_slices; ++index)); do echo "base $index"; done
}

pending="$(mktemp "$run_dir/pending.XXXXXX")"
while read -r kind index; do
  [ -e "$run_dir/done/${kind}_$(printf '%05d' "$index").log" ] || echo "$kind $index"
done < <(list_slices) > "$pending"
echo "$(date '+%F %T') pending slices: $(wc -l < "$pending") of $((base_slices + ramsey_slices))"
status=0
xargs -r -a "$pending" -P "$workers" -L 1 "$root/run.sh" --slice || status=$?
rm -f "$pending"

finished="$(find "$run_dir/done" -name '*.log' | wc -l)"
echo "$(date '+%F %T') finished slices: $finished of $((base_slices + ramsey_slices))"
if [ "$status" != 0 ] || [ "$finished" != $((base_slices + ramsey_slices)) ]; then
  echo "RUN INCOMPLETE; failed slices:" >&2
  ls "$run_dir/failed" >&2
  exit 1
fi
handled="$(cat "$run_dir"/done/base_*.log | awk '$1 == "bases" { total += $2 } END { print total }')"
[ "$handled" = "$expected_bases" ] || { echo "RUN INCOMPLETE: $handled bases handled" >&2; exit 1; }
find "$run_dir/found" -name '*.g6' -print0 | sort -z | xargs -0 cat | sort -u > "$run_dir/maximal18.tmp"
mv "$run_dir/maximal18.tmp" "$run_dir/maximal18.g6"
cat "$run_dir"/done/base_*.log | awk '$1 == "bases" { for (i = 1; i < NF; i += 2) total[$i] += $(i + 1) } END { for (name in total) printf "%s %.0f\n", name, total[name] }' | sort > "$run_dir/totals.txt"
cat "$run_dir/totals.txt"
echo "maximal K4-free graphs on 18 vertices with chi >= 6 and alpha 4: $(wc -l < "$run_dir/maximal18.g6")"
