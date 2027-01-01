#!/usr/bin/env bash
set -uo pipefail
source_file=src/levelsearch.cpp
out=${1:-tests/out/broken}
mkdir -p "$out" bin/broken
declare -A patches=(
  [skip_multiplier_one]='s/if (span > 0) extendFrom(prime, 1, span, sieve, found);/if (span > 1) extendFrom(prime, 2, span, sieve, found);/'
  [bound_off_by_one]='s/(bound - 1) \/ (2 \* /(bound - 2) \/ (2 * /g'
  [height_of_two_zero]='/int heightOf(u64 prime) const {/,/return 2;/s/if (prime == 2) return 1;/if (prime == 2) return 0;/'
  [no_prime_powers]='s/        primePowers_.push_back({power, prime});/        break;/'
  [cofactor_ignored]='s/if (cofactor > 1) {/if (cofactor > u64{1} << 62) {/'
  [sieve_wrong_residue]='s/const u64 forbidden = small - inverseModulo(stepResidue, small);/const u64 forbidden = inverseModulo(stepResidue, small);/'
)
caught=0
total=0
for name in "${!patches[@]}"; do
  total=$((total + 1))
  variant="bin/broken/$name.cpp"
  sed "${patches[$name]}" "$source_file" > "$variant"
  if cmp -s "$variant" "$source_file"; then
    echo "ERROR patch $name changed nothing"
    continue
  fi
  g++ -O3 -march=native -fopenmp -std=c++20 -o "bin/broken/$name" "$variant" 2> "$out/$name.compile.txt" || {
    echo "ERROR $name does not compile"
    continue
  }
  log="$out/$name.txt"
  : > "$log"
  failed=0
  bash tests/small_controls.sh "bin/broken/$name" "$out/${name}_small" >> "$log" 2>&1 || failed=1
  for bound in 22111003847 22111003846; do
    rm -rf "$out/work_${name}_$bound"
    "bin/broken/$name" 17 "$bound" --threads 8 --phase-a-limit 3000000000 --work "$out/work_${name}_$bound" \
      --summary "$out/${name}_H17_B$bound.txt" > /dev/null 2>> "$log" || {
      echo "FAIL run H=17 B=$bound exited with an error" >> "$log"
      failed=1
    }
    rm -rf "$out/work_${name}_$bound"
  done
  python3 tools/check_published.py --minima "$out/${name}_H17_B22111003847.txt" 17 \
    --expect "$out/${name}_H17_B22111003847.txt" 17 1 22111003847 \
    --expect "$out/${name}_H17_B22111003846.txt" 17 0 - >> "$log" 2>&1 || failed=1
  failing_checks=$(grep -c "^FAIL" "$log")
  if [ "$failed" = 1 ]; then
    caught=$((caught + 1))
    echo "CAUGHT $name: $failing_checks failing checks, first: $(grep -m1 "^FAIL" "$log")"
  else
    echo "MISSED $name: every control passed"
  fi
done
echo "broken variants caught: $caught of $total"
exit $((caught != total))
