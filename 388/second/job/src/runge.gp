default(parisize, "256M");

Fpoly(k) = {
  my(m = k \ 2);
  prod(i = 1, m, 'X^2 - (2*i - 1)^2) + 4^m;
}

seriescoeffs(k, nterms) = {
  my(m = k \ 2, F = Fpoly(k), G, s);
  G = subst(F, 'X, 1/'t) * 't^(2*m);
  G = simplify(G);
  s = sqrt(G + O('t^(nterms + 1)));
  vector(nterms + 1, j, polcoef(s, j - 1, 't));
}

triangularQ(k) = {
  my(m = k \ 2, F = Fpoly(k), q = vector(m + 1), partial, target);
  q[1] = 1;
  for (j = 1, m,
    partial = sum(i = 0, j - 1, q[i + 1] * 'X^(m - i));
    target = polcoef(F, 2*m - j, 'X) - polcoef(partial^2, 2*m - j, 'X);
    q[j + 1] = target / 2);
  sum(i = 0, m, q[i + 1] * 'X^(m - i));
}

allcoeffspositive(P) = {
  my(d = poldegree(P, 't));
  for (i = 0, d, if (polcoef(P, i, 't) <= 0, return(0)));
  1;
}

fujiwarabelow(P, X1) = {
  my(n = poldegree(P, 'X), an = polcoef(P, n, 'X), half = X1 / 2, r);
  if (an <= 0, return(0));
  for (i = 1, n,
    r = abs(polcoef(P, n - i, 'X) / an);
    if (i == n, r = r / 2);
    if (r >= half^i, return(0)));
  1;
}

cauchybound(P) = {
  my(n = poldegree(P, 'X), an = polcoef(P, n, 'X));
  1 + vecmax(vector(n, i, abs(polcoef(P, i - 1, 'X) / an)));
}

proveabove(name, P, X1, logfile) = {
  my(shifted, taylor, sturm, fuji, atx1, cb);
  shifted = subst(P, 'X, X1 + 't);
  taylor = allcoeffspositive(shifted);
  sturm = polsturm(P, [X1, +oo]);
  atx1 = subst(P, 'X, X1);
  fuji = fujiwarabelow(P, X1);
  cb = cauchybound(P);
  write(logfile, name, ": degree ", poldegree(P, 'X), ", leading coefficient ", polcoef(P, poldegree(P, 'X), 'X));
  write(logfile, name, ": all ", poldegree(shifted, 't) + 1, " coefficients of ", name, "(X1 + t) are positive: ", taylor);
  write(logfile, name, ": minimum coefficient of ", name, "(X1 + t): ", vecmin(Vec(shifted)));
  write(logfile, name, ": polsturm on [X1, +oo) = ", sturm);
  write(logfile, name, ": value at X1 positive: ", atx1 > 0);
  write(logfile, name, ": Fujiwara bound below X1 (exact rational test): ", fuji);
  write(logfile, name, ": Cauchy bound = ", precision(cb * 1., 20), " (below X1: ", cb < X1, ")");
  taylor && sturm == 0 && atx1 > 0;
}

runge(k, x1, paramfile, logfile) = {
  my(m, F, g, Q, Qt, D, c, cp, S, X1, eps, Lo, Hi, L, Rhi, Rlo, Phi, Plo, Ppos, ok, okall, width, cpformula, further);
  if (k % 4 != 0, error("k must be divisible by 4"));
  m = k \ 2;
  F = Fpoly(k);
  g = seriescoeffs(k, m + 8);
  Q = sum(i = 0, m, g[i + 1] * 'X^(m - i));
  Qt = triangularQ(k);
  okall = 1;
  write(logfile, "k = ", k, ", m = ", m, ", x1 = ", x1);
  write(logfile, "Q from the series square root equals Q from the triangular solve: ", Q == Qt);
  okall = okall && (Q == Qt);
  D = denominator(content(Q));
  write(logfile, "D (common denominator of the coefficients of Q) = ", D);
  for (j = 1, 7, if (j % 2 == 1,
    write(logfile, "coefficient of X^", -j, " in sqrt(F) = ", g[m + j + 1]);
    okall = okall && (g[m + j + 1] == 0)));
  c = g[m + 3];
  cp = g[m + 5];
  further = [g[m + 7], g[m + 9]];
  S = F - Q^2;
  write(logfile, "deg(F - Q^2) = ", poldegree(S, 'X), " (expected m - 2 = ", m - 2, ")");
  okall = okall && (poldegree(S, 'X) == m - 2);
  write(logfile, "c = ", c);
  write(logfile, "c = lc(F - Q^2)/2: ", c == polcoef(S, m - 2, 'X) / 2);
  okall = okall && (c == polcoef(S, m - 2, 'X) / 2);
  cpformula = polcoef(S, m - 4, 'X) / 2 - c * polcoef(Q, m - 2, 'X);
  write(logfile, "c' = ", cp);
  write(logfile, "c' = s_{m-4}/2 - c q_{m-2}: ", cp == cpformula);
  okall = okall && (cp == cpformula);
  write(logfile, "c < 0: ", c < 0, ", c' < 0: ", cp < 0);
  okall = okall && (c < 0) && (cp < 0);
  write(logfile, "|c| ~ ", precision(abs(c) * 1., 12), " ~ 2^", precision(log(abs(c)) / log(2), 8));
  write(logfile, "|c'| ~ ", precision(abs(cp) * 1., 12));
  write(logfile, "next terms: X^-6: ", further[1], ", X^-8: ", further[2]);
  X1 = 2 * x1 + k - 1;
  eps = 2 * abs(cp) / X1^2;
  Lo = floor(D * abs(c)) + 1;
  Hi = ceil(D * (abs(c) + eps)) - 1;
  L = Hi \ X1^2;
  write(logfile, "X1 = 2 x1 + k - 1 = ", X1);
  write(logfile, "eps = 2|c'|/X1^2 = ", eps, " ~ ", precision(eps * 1., 12));
  write(logfile, "Lo = floor(D|c|) + 1 = ", Lo);
  write(logfile, "Hi = ceil(D(|c| + eps)) - 1 = ", Hi);
  width = Hi - Lo + 1;
  write(logfile, "number of integers in the window [Lo, Hi] = ", width);
  write(logfile, "one X per l: (Hi - Lo)^2 < 4 Lo: ", (Hi - Lo)^2 < 4 * Lo);
  okall = okall && ((Hi - Lo)^2 < 4 * Lo);
  write(logfile, "L = floor(Hi / X1^2) = ", L);
  Rhi = Q + c / 'X^2;
  Rlo = Q + c / 'X^2 + 2 * cp / 'X^4;
  Phi = simplify('X^4 * (Rhi^2 - F));
  Plo = simplify('X^8 * (F - Rlo^2));
  Ppos = simplify('X^4 * Rlo);
  write(logfile, "Phi = X^4 (Rhi^2 - F) is a polynomial: ", type(Phi) == "t_POL");
  write(logfile, "Plo = X^8 (F - Rlo^2) is a polynomial: ", type(Plo) == "t_POL");
  write(logfile, "Ppos = X^4 Rlo is a polynomial: ", type(Ppos) == "t_POL");
  okall = okall && type(Phi) == "t_POL" && type(Plo) == "t_POL" && type(Ppos) == "t_POL";
  write(logfile, "leading coefficient of Phi = ", pollead(Phi), " = -2c': ", pollead(Phi) == -2 * cp);
  write(logfile, "leading coefficient of Plo = ", pollead(Plo), " = -2c': ", pollead(Plo) == -2 * cp);
  ok = proveabove("Phi", Phi, X1, logfile); okall = okall && ok;
  ok = proveabove("Plo", Plo, X1, logfile); okall = okall && ok;
  ok = proveabove("Ppos", Ppos, X1, logfile); okall = okall && ok;
  write(logfile, "F > 0 on [X1, oo): X1 > 2m - 1: ", X1 > 2 * m - 1);
  okall = okall && (X1 > 2 * m - 1);
  write(logfile, "ENCLOSURE_AND_DATA_OK ", okall);
  write(paramfile, "k ", k);
  write(paramfile, "m ", m);
  write(paramfile, "x1 ", x1);
  write(paramfile, "X1 ", X1);
  write(paramfile, "D ", D);
  write(paramfile, "c_num ", numerator(c));
  write(paramfile, "c_den ", denominator(c));
  write(paramfile, "cp_num ", numerator(cp));
  write(paramfile, "cp_den ", denominator(cp));
  write(paramfile, "eps_num ", numerator(eps));
  write(paramfile, "eps_den ", denominator(eps));
  write(paramfile, "Lo ", Lo);
  write(paramfile, "Hi ", Hi);
  write(paramfile, "L ", L);
  for (i = 0, m, write(paramfile, "DQ ", m - i, " ", D * polcoef(Q, m - i, 'X)));
  write(paramfile, "proof_ok ", okall);
  okall;
}
