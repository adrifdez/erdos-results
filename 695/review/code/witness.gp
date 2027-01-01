default(parisize, 10^8);
chain = [2, 5, 11, 89, 179, 359, 719, 1439, 2879, 414577, 1658309, 3316619, 26532953, 53065907, 4457536189, 106980868537, 641885211223, 3851311267339, 92431470416137, 369725881664549, 739451763329099, 1478903526658199, 2957807053316399];
print("length = ", #chain);
print("all isprime = ", vecmin(apply(x -> isprime(x), chain)));
print("all proven (isprime flag 2, APRCL) = ", vecmin(apply(x -> isprime(x, 2) != 0, chain)));
print("strictly increasing = ", vecmin(vector(#chain - 1, i, chain[i] < chain[i+1])));
print("each divides next minus one = ", vecmin(vector(#chain - 1, i, (chain[i+1] - 1) % chain[i] == 0)));
print("multipliers k_i = (c_{i+1}-1)/c_i: ", vector(#chain - 1, i, (chain[i+1] - 1) / chain[i]));
memo = Map();
height(p) = {
  my(v, f, best);
  if (p == 2, return(1));
  if (mapisdefined(memo, p, &v), return(v));
  if (!isprime(p), error("not prime: ", p));
  f = factor(p - 1)[, 1];
  best = 0;
  for (i = 1, #f, best = max(best, height(f[i])));
  mapput(memo, p, best + 1);
  best + 1;
}
B = 2957807053316399;
print("factor(B-1) = ", factor(B - 1));
print("H(B) = ", height(B));
print("H of each chain element = ", apply(height, chain));
print("primes visited in the factor tree of B: ", #memo);
t = B; path = [t];
while (t > 2, f = factor(t - 1)[, 1]; hb = height(t) - 1; for (i = 1, #f, if (height(f[i]) == hb, t = f[i]; break)); path = concat([t], path));
print("a maximal chain found by descending the factor tree: ", path);
print("its length = ", #path);
