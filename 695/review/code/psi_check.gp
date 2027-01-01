sprp(n, a) = {
  my(d = n - 1, s = valuation(d, 2), x);
  d >>= s;
  x = Mod(a, n)^d;
  if (x == 1 || x == -1, return(1));
  for (i = 1, s - 1, x = x^2; if (x == -1, return(1)));
  0;
}
psiv = [2047, 1373653, 25326001, 3215031751, 2152302898747, 3474749660383, 341550071728321, 3825123056546413051];
ks = [1, 2, 3, 4, 5, 6, 7, 9];
{
for (i = 1, #psiv,
  my(n = psiv[i], k = ks[i], P = primes(12), passes = vector(12, t, sprp(n, P[t])));
  print("psi_", k, " = ", n, " composite=", !isprime(n), " spsp to first ", k, " primes=", vecmin(passes[1..k]), " passes to bases 2..37: ", passes));
}
