runge(k, X1, ebrute) =
{
  my(m = k / 2, F, f, s, Q, c, c1, odd_ok, H1, H2, H3, H4, res, den, img, M2, Nlo, W, Nhi);
  F = prod(i = 1, m, X^2 - (2*i - 1)^2) + 4^m;
  f = sum(j = 0, 2*m, polcoeff(F, 2*m - j, X) * t^j);
  s = sqrt(f + O(t^(m + 6)));
  Q = sum(j = 0, m, polcoeff(s, j) * X^(m - j));
  odd_ok = (polcoeff(s, m + 1) == 0) && (polcoeff(s, m + 3) == 0);
  c = polcoeff(s, m + 2);
  c1 = polcoeff(s, m + 4);
  den = denominator(content(Q));
  H1 = X^2 * Q + c;
  H2 = H1^2 - X^4 * F;
  H3 = X^4 * Q + c * X^2 + 2 * c1;
  H4 = X^8 * F - H3^2;
  res = vector(4, i, my(H = [H1, H2, H3, H4][i]); [polsturm(H, [X1, +oo]), sign(subst(H, X, X1)), sign(pollead(H))]);
  M2 = 2^ebrute;
  img = Set(vector(M2 / 2, j, lift(Mod(subst(Q, X, 2*j - 1), M2))));
  W = floor(2 * abs(c1) / X1^2);
  Nlo = abs(c) + 1;
  Nhi = abs(c) + W;
  print("k=", k, " m=", m);
  print("Q_denominator=", den, " odd_terms_vanish=", odd_ok);
  print("c=", c);
  print("c1=", c1);
  print("F_minus_Q2_degree=", poldegree(F - Q^2), " F_minus_Q2_leading=", pollead(F - Q^2), " equals_2c=", pollead(F - Q^2) == 2 * c);
  print("sturm_roots_in_[X1,oo)_sign_at_X1_sign_lead H1..H4: ", res);
  print("image_of_Q_mod_2^", ebrute, "_over_odd_X: size=", #img, " values=", if(#img <= 4, img, "many"));
  print("N_lo=", Nlo);
  print("N_hi=", Nhi);
  print("W=", W);
  print("l_max=", floor(Nhi / X1^2));
}

runge_false(k, X1, ebrute) =
{
  my(m = k / 2, F, f, s, Q, c, c1, B2, B4, M2, img);
  F = prod(i = 1, m, X^2 - (2*i - 1)^2) + 4^m;
  f = sum(j = 0, 2*m, polcoeff(F, 2*m - j, X) * t^j);
  s = sqrt(f + O(t^(m + 6)));
  Q = sum(j = 0, m, polcoeff(s, j) * X^(m - j));
  c = polcoeff(s, m + 2);
  c1 = polcoeff(s, m + 4);
  B2 = (X^2 * Q + c - 1)^2 - X^4 * F;
  B4 = X^8 * F - (X^4 * Q + c * X^2 + c1)^2;
  print("false claim B2: sturm roots in [X1,oo)=", polsturm(B2, [X1, +oo]), " sign at X1=", sign(subst(B2, X, X1)), " sign lead=", sign(pollead(B2)));
  print("false claim B4: sturm roots in [X1,oo)=", polsturm(B4, [X1, +oo]), " sign at X1=", sign(subst(B4, X, X1)), " sign lead=", sign(pollead(B4)));
  M2 = 2^(ebrute + 1);
  img = Set(vector(M2 / 2, j, lift(Mod(subst(Q, X, 2*j - 1), M2))));
  print("false claim: Q constant mod 2^", ebrute + 1, " over odd X; image size=", #img);
}
