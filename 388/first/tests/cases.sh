source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

case_sieve_k4() {
    local binary="$1" name="${1}_sieve_k4"
    params "$name" --k 4 --x1 200000 --sieve-only --sieve-chunk 50000
    search "$binary" "$name" sieve || true
    local line
    line="$(summary_line "$name" '^sieve survivors')"
    echo "  k=4 x in [1, 200000]: $line"
    verdict "k=4 sieve keeps every x ($binary)" "$([ "$line" = "sieve survivors 200000  (P_k(x)+1 a perfect square for 200000)" ] && echo 1 || echo 0)"
}

case_sieve_k6() {
    local binary="$1" name="${1}_sieve_k6"
    params "$name" --k 6 --x1 2000000 --sieve-only --sieve-chunk 500000
    search "$binary" "$name" sieve || true
    local line solutions
    line="$(summary_line "$name" '^sieve survivors')"
    solutions="$(summary_line "$name" '^solutions x')"
    echo "  k=6 x in [1, 2000000]: $line; $solutions"
    verdict "k=6 sieve keeps x = 2 ($binary)" "$(grep -q '^  survivor x=2 P_k(x)+1_square=1$' "$work/$name.summary.txt" && [ "$solutions" = "solutions x: [2]" ] && echo 1 || echo 0)"
}

case_full() {
    local binary="$1" k="$2" x1="$3" name="${1}_full_k${2}_x${3}"
    shift 3
    params "$name" --k "$k" --x1 "$x1" "$@"
    local start end
    start=$(date +%s)
    search "$binary" "$name" all || true
    end=$(date +%s)
    local result
    result="$(tail -n 1 "$work/$name.summary.txt")"
    echo "  k=$k x1=$x1 wall=$((end - start))s threads=$THREADS"
    grep -E '^(ell range|ell tested|window hits|sieve survivors|ell cpu|sieve cpu)' "$work/$name.summary.txt" | sed 's/^/    /'
    echo "    $result"
    verdict "k=$k full run with x1=$x1 finds no solution ($binary)" "$([ "$result" = "RESULT k=$k solutions=0" ] && echo 1 || echo 0)"
}

case_planted() {
    local binary="$1" label="$2" ell0="$3" X0="$4" delta="$5" expect="$6" ell_lo="$7" ell_hi="${8:-}"
    local name="${binary}_planted_${label}"
    local range=(--ell-lo "$ell_lo")
    [ -n "$ell_hi" ] && range+=(--ell-hi "$ell_hi")
    params "$name" --k 52 --x1 300000000000000 --planted "$ell0" "$X0" "$delta" "${range[@]}" \
        --sieve-lo 1 --sieve-hi 1 --ell-chunk 4000000
    search "$binary" "$name" ell || true
    local found=0
    has_hit "$name" "$ell0" "$X0" && found=1
    local hits
    hits="$(summary_line "$name" '^window hits')"
    echo "  planted $label: ell0=$ell0 X0=$X0 (log2 X0 = $(python3 -c "import math; print(f'{math.log2($X0):.1f}')")) delta=$delta expect=$expect found=$found; range $(summary_line "$name" '^ell range' | cut -d' ' -f3-4); $hits"
    if [ "$expect" = in ]; then
        verdict "planted $label reported ($binary)" "$found"
    else
        verdict "planted $label (outside the window) not reported ($binary)" "$((1 - found))"
    fi
}

planted_suite() {
    local binary="$1"
    local values ell0 X0 E
    read -r ell0 X0 E < <(python3 "$here/planted_values.py" 52 300000000000000 1000)
    case_planted "$binary" small_low "$ell0" "$X0" 1 in 1 3000
    case_planted "$binary" small_high "$ell0" "$X0" "$((E - 1))" in 1 3000
    case_planted "$binary" small_out_low "$ell0" "$X0" 0 out 1 3000
    case_planted "$binary" small_out_high "$ell0" "$X0" "$E" out 1 3000
    read -r ell0 X0 E < <(python3 "$here/planted_values.py" 52 300000000000000 672244)
    case_planted "$binary" edge_low "$ell0" "$X0" 1 in 600000 1700000
    case_planted "$binary" edge_high "$ell0" "$X0" "$((E - 1))" in 600000 1700000
    case_planted "$binary" edge_out_high "$ell0" "$X0" "$E" out 600000 1700000
    read -r ell0 X0 E < <(python3 "$here/planted_values.py" 52 300000000000000 1000000007)
    case_planted "$binary" mid_low "$ell0" "$X0" 1 in 999000000 1001000000
    case_planted "$binary" mid_high "$ell0" "$X0" "$((E - 1))" in 999000000 1001000000
    case_planted "$binary" mid_out_high "$ell0" "$X0" "$E" out 999000000 1001000000
    case_planted "$binary" mid_out_low "$ell0" "$X0" 0 out 999000000 1001000000
    read -r ell0 X0 E < <(python3 "$here/planted_values.py" 52 300000000000000 top)
    case_planted "$binary" top_low "$ell0" "$X0" 1 in "$((ell0 - 2000000))"
    case_planted "$binary" top_high "$ell0" "$X0" "$((E - 1))" in "$((ell0 - 2000000))"
    case_planted "$binary" top_out_high "$ell0" "$X0" "$E" out "$((ell0 - 2000000))"
}

case_agreement() {
    local binary="$1" label="$2" ell_lo="$3" ell_hi="$4"
    local name="${binary}_agree_${label}"
    params "$name" --k 52 --x1 300000000000000 --eps-scale 100000 --ell-lo "$ell_lo" --ell-hi "$ell_hi" \
        --sieve-lo 1 --sieve-hi 1 --ell-chunk 2500000
    cp "$work/$name.params" "$work/${name}_exact.params"
    search "$binary" "$name" ell || true
    export FORCE_EXACT=1
    search "$binary" "${name}_exact" ell || true
    unset FORCE_EXACT
    grep '^  hit ' "$work/$name.summary.txt" > "$work/$name.hits" || true
    grep '^  hit ' "$work/${name}_exact.summary.txt" > "$work/${name}_exact.hits" || true
    local count passes
    count=$(wc -l < "$work/${name}_exact.hits")
    passes="$(summary_line "$name" '^ell tested')"
    echo "  agreement $label: ell in [$ell_lo, $ell_hi], eps x 100000: exact-only hits=$count, prefilter run: $passes"
    verdict "prefilter + exact == exact-only on $label ($binary)" "$(cmp -s "$work/$name.hits" "$work/${name}_exact.hits" && [ "$count" -gt 0 ] && echo 1 || echo 0)"
}

agreement_suite() {
    local binary="$1"
    case_agreement "$binary" near_dd_min 672234 872234
    case_agreement "$binary" middle 1000000000 1010000000
    case_agreement "$binary" near_top 2400000000000 2400020000000
}
