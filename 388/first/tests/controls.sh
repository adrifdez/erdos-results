#!/usr/bin/env bash
source "$(dirname "${BASH_SOURCE[0]}")/cases.sh"
groups=("${@:-build selfcheck sieve small published planted agreement}")
groups=(${groups[*]})
for group in "${groups[@]}"; do
    case "$group" in
        build)
            echo "== build"
            build search
            sha256sum "$src/search.cpp" "$src/runge.py" "$src/summary.py" | sed 's/^/  /'
            ;;
        selfcheck)
            echo "== selfcheck (sieve block machinery, vector vs scalar prefilter, prefilter error vs exact)"
            params self52 --k 52 --x1 300000000000000
            pin "$work/search" selfcheck "$work/self52.params" | sed 's/^/  k=52 /'
            params self6 --k 6 --x1 2000000 --sieve-only
            pin "$work/search" selfcheck "$work/self6.params" | sed 's/^/  k=6 /'
            params self44 --k 44 --x1 500000000000
            pin "$work/search" selfcheck "$work/self44.params" | sed 's/^/  k=44 /'
            ;;
        sieve)
            echo "== sieve controls"
            case_sieve_k4 search
            case_sieve_k6 search
            ;;
        small)
            echo "== full runs k = 32, 36, 40 (x_max of Martinez Llinares)"
            case_full search 32 1000000000 --sieve-chunk 100000000 --ell-chunk 100000
            case_full search 36 20000000000 --sieve-chunk 1000000000 --ell-chunk 1000000
            case_full search 40 400000000000 --sieve-chunk 10000000000 --ell-chunk 10000000
            ;;
        published)
            echo "== full runs k = 44, 48 (x1 of Torres)"
            case_full search 44 500000000000 --sieve-chunk 10000000000 --ell-chunk 200000000
            case_full search 48 18000000000000 --sieve-chunk 200000000000 --ell-chunk 1000000000
            ;;
        referee)
            echo "== full runs k = 44, 48 (x1 of the referee of Torres)"
            case_full search 44 450000000000 --sieve-chunk 10000000000 --ell-chunk 200000000
            case_full search 48 9000000000000 --sieve-chunk 200000000000 --ell-chunk 2000000000
            ;;
        planted)
            echo "== planted solutions, k = 52 data, |c| replaced by ell0 X0^2 - delta, same eps"
            planted_suite search
            ;;
        agreement)
            echo "== prefilter + exact vs exact-only, k = 52 data with eps x 100000"
            agreement_suite search
            ;;
        collect)
            mkdir -p "$out/runs"
            cp "$work"/*.summary.txt "$work"/*.proof "$out/runs/"
            cp "$work/self52.proof" "$out/proof_k52.txt"
            echo "== collected $(ls "$out/runs" | wc -l) summary and proof files into tests/out/runs"
            ;;
        *)
            echo "unknown group $group" >&2
            exit 2
            ;;
    esac
done
