#!/usr/bin/env bash
source "$(dirname "${BASH_SOURCE[0]}")/cases.sh"

describe() {
    case "$1" in
        1) echo "ell range off by one: the last ell (ell_max) is never tested" ;;
        2) echo "prefilter margin too small: theta = half the window part, no rounding part" ;;
        3) echo "prefilter drops the low word Ll of L (single-double L)" ;;
        4) echo "wrong residue pattern: residue 0 of P_k(x)+1 is rejected" ;;
        5) echo "wrong sieve offset: block residues computed for x_start + 1" ;;
        6) echo "exact step uses floor(sqrt) instead of ceil(sqrt) for X" ;;
    esac
}

run_variant() {
    local variant="$1"
    local binary="search_broken$variant"
    build "$binary" -DBROKEN="$variant"
    case "$variant" in
        1)
            planted_suite "$binary" | grep -E 'top_|^(PASS|FAIL) planted top'
            case_full "$binary" 40 400000000000 --sieve-chunk 10000000000 --ell-chunk 10000000
            ;;
        2 | 3)
            planted_suite "$binary"
            agreement_suite "$binary"
            ;;
        4 | 5)
            case_sieve_k4 "$binary"
            case_sieve_k6 "$binary"
            ;;
        6)
            planted_suite "$binary"
            ;;
    esac
}

variants=("${@:-1 2 3 4 5 6}")
variants=(${variants[*]})
for variant in "${variants[@]}"; do
    echo "== broken variant $variant: $(describe "$variant")"
    output="$(run_variant "$variant")"
    echo "$output"
    failures=$(grep -c '^FAIL' <<< "$output" || true)
    if [ "$failures" -gt 0 ]; then
        echo "CAUGHT broken variant $variant: $failures control(s) fail"
    else
        echo "NOT CAUGHT broken variant $variant"
    fi
done
