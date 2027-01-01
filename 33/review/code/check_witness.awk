/^#/ || NF < 3 { next }
{
    k = $1; n = $2; cnt = split($3, el, ",")
    delete hit; delete seen; bad = 0; distinct = 0
    for (i = 1; i <= cnt; i++) {
        d = el[i] + 0
        if (d < 0 || d > n) bad = 1
        if (!(d in seen)) { seen[d] = 1; distinct++ }
        for (m = 0; d + m * m <= n; m++) hit[d + m * m] = 1
    }
    miss = 0
    for (x = 0; x <= n; x++) if (!(x in hit)) miss++
    ok = (!bad && miss == 0 && distinct <= k)
    printf "k=%d N=%d distinct=%d uncovered=%d out_of_range=%d -> %s\n", k, n, distinct, miss, bad, ok ? "VALID" : "INVALID"
}
