#!/bin/bash
set -u
root=$(cd "$(dirname "$0")/.." && pwd)
src=$root/src
controls=$root/controls
logs=$root/logs
rm -rf "$controls"
python3 -I "$src/make_controls.py" "$root/data" "$controls" 769
: > "$logs/controls.log"
mismatches=0
while IFS=$'\t' read -r path dim residue expect name; do
  for tool in cellcount pairwise greedy; do
    case $tool in
      cellcount) out=$("$src/cellcount" "$path" "$dim" "$residue") ;;
      pairwise) out=$("$src/pairwise" "$path" "$dim" "$residue") ;;
      greedy) out=$(python3 -I "$src/greedy_check.py" "$path" "$dim" "$residue") ;;
    esac
    got=${out%% *}
    verdict=OK
    if [ "$got" != "$expect" ]; then verdict=MISMATCH; mismatches=$((mismatches + 1)); fi
    printf '%s\t%s\texpect=%s\tgot=%s\t%s\n' "$verdict" "$tool" "$expect" "$got" "$out" >> "$logs/controls.log"
  done
done < "$controls/manifest.tsv"
echo "controls: $(grep -c '^OK' "$logs/controls.log") as expected, $mismatches mismatches"
