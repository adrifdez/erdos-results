bf(N) = {
  my(S = sum(n = 1, N, n!), B = sqrtnint(S, 5) + 1, P = max(B, 50), f = vector(N, n, n!), C = 0, npow = 0, m = f[N], g = 0, b, F, okC, okP, p, e, t0 = getabstime());
  if (B^5 <= S || (B - 1)^5 > S, error("B"));
  for (k = 0, 2^(N - 1) - 1,
    if (k > 0, b = valuation(k, 2); g = bitxor(g, 2^b); if (bittest(g, b), m += f[b + 1], m -= f[b + 1]));
    F = factor(m);
    okC = 1; okP = 1;
    for (i = 1, #F~, p = F[i, 1]; e = F[i, 2]; if (e == 1, okP = 0; if (p <= P, okC = 0)));
    if (okC, C++);
    if (okP, npow++; printf("BFPOW %d idx=%d value=%d\n", N, g, m)));
  printf("BF N=%d B=%d P=%d C=%d powerful=%d ms=%d\n", N, B, P, C, npow, getabstime() - t0);
};
lo = eval(getenv("LO")); hi = eval(getenv("HI"));
for (N = lo, hi, bf(N));
quit;
