c = [2, 5, 11, 89, 179, 359, 719, 1439, 2879, 414577, 1658309, 3316619, 26532953, 53065907, 4457536189, 106980868537, 641885211223, 3851311267339, 92431470416137, 369725881664549, 739451763329099, 1478903526658199, 2957807053316399];
ok = (#c == 23);
for (i = 1, #c, if (!isprime(c[i]), ok = 0; print("not prime: ", c[i])));
for (i = 2, #c, if (c[i] <= c[i-1] || (c[i] - 1) % c[i-1] != 0, ok = 0; print("bad link at ", i)));
print("length=", #c, " all_prime_and_links=", ok);
print("factor(B-1)=", factor(c[23] - 1));
print("largest prime factor chain check: ", vector(22, i, c[i+1] - 1 == 0 || vecmax(factor(c[i+1] - 1)[,1]) == c[i]));
