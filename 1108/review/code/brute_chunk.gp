bfc(N, K, KOF) = {
  my(S = sum(n = 1, N, n!), B = sqrtnint(S, 5) + 1, P = max(B, 50), f = vector(N, n, n!), C = 0, npow = 0, tot = 2^(N - 1), k0 = (tot * K) \ KOF, k1 = (tot * (K + 1)) \ KOF, g, m, b, F, okC, okP, p, e, t0 = getabstime());
  if (B^5 <= S || (B - 1)^5 > S, error("B"));
  g = bitxor(k0, k0 >> 1);
  m = f[N] + sum(j = 1, N - 1, if (bittest(g, j - 1), f[j], 0));
  for (k = k0, k1 - 1,
    if (k > k0, b = valuation(k, 2); g = bitxor(g, 2^b); if (bittest(g, b), m += f[b + 1], m -= f[b + 1]));
    F = factor(m);
    okC = 1; okP = 1;
    for (i = 1, #F~, p = F[i, 1]; e = F[i, 2]; if (e == 1, okP = 0; if (p <= P, okC = 0)));
    if (okC, C++);
    if (okP, npow++; printf("BFPOW %d idx=%d value=%d\n", N, g, m)));
  printf("BFCHUNK N=%d K=%d KOF=%d range=[%d,%d) B=%d P=%d C=%d powerful=%d ms=%d\n", N, K, KOF, k0, k1, B, P, C, npow, getabstime() - t0);
};
bfc(eval(getenv("NN")), eval(getenv("K")), eval(getenv("KOF")));
quit;
