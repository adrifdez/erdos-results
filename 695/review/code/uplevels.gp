B = 2957807053316399; H = 23;
Y(j) = B \ 2^(H - j);
j0 = 15;
S = readvec(Str("main_jd9_S", j0, ".txt"));
print("gp uplevels: read S_", j0, " with ", #S, " elements, sorted=", S == vecsort(S,, 8));
ok = 1;
{
for (j = j0 + 1, H,
  my(y = Y(j), L = List(), ncand = 0, t0 = getwalltime());
  for (i = 1, #S,
    my(q = S[i], t = 2 * q);
    forstep(c = 1 + t, y, t, ncand++; if (isprime(c), listput(L, c))));
  my(T = Set(Vec(L)));
  my(D = readvec(Str("main_jd9_S", j, ".txt")));
  my(same = (T == D));
  if (!same, ok = 0);
  print("gp level ", j, " Y=", y, " candidates=", ncand, " gp_count=", #T, " cpp_count=", #D, " identical=", same, " time=", (getwalltime() - t0) / 1000., "s");
  S = T);
}
print("gp final S_23 = ", S);
print("gp uplevels all identical = ", ok);
