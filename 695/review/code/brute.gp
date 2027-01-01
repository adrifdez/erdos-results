X = 10^8;
Hv = vectorsmall(X \ 2 + 2);
t0 = getwalltime();
forprime(p = 3, X, my(f = factor(p - 1)[, 1], h = 1); for (i = 2, #f, h = max(h, Hv[(f[i] + 1) \ 2])); Hv[(p + 1) \ 2] = h + 1);
print("brute: heights of all primes <= ", X, " computed in ", (getwalltime() - t0) / 1000., " s");
ht(p) = if (p == 2, 1, Hv[(p + 1) \ 2]);
firsts = vector(30, i, 0);
forprime(p = 2, X, my(h = ht(p)); for (j = 1, h, if (firsts[j] == 0, firsts[j] = p)));
print("brute: least prime with H >= h, h = 1..: ", select(x -> x > 0, firsts));
cases = [[14, 100000000], [13, 14619833], [13, 14619832], [12, 54321987], [10, 99999999], [9, 2879], [9, 2878], [8, 1000000], [6, 777777], [3, 1000], [2, 100], [11, 66666667], [14, 36449279], [14, 36449278], [12, 1266767], [12, 1266766]];
{
for (c = 1, #cases,
  my(H = cases[c][1], B = cases[c][2], Y = vector(H, j, B \ 2^(H - j)), N = vector(H), top = List());
  forprime(p = 2, B, my(h = ht(p)); for (j = 1, min(h, H), if (p <= Y[j], N[j]++)); if (h >= H, listput(top, p)));
  print("CASE ", H, " ", B, " COUNTS ", N, " TOP ", Vec(top)));
}
