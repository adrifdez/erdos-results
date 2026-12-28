# Specification: maximum sumset size of k-subsets of an interval

For integers k ≥ 1 and n ≥ k, let

    s(k, n) = max { |A + A| : A ⊆ {1, …, n}, |A| = k },

where A + A = {a + b : a, b ∈ A}, including a = b. So |A + A| ≤ C(k+1, 2) = k(k+1)/2, with equality exactly when all the sums a + b (a ≤ b) are distinct, i.e. when A is a Sidon set (a Golomb ruler).

Translating A does not change |A + A|, so s(k, n) = max over 0 ≤ D ≤ n − 1 of g(k, D), where

    g(k, D) = max { |A + A| : A ⊆ {0, …, D}, |A| = k, 0 ∈ A, D ∈ A }.

s(k, n) is non-decreasing in n and reaches C(k+1, 2) at n = G(k) + 1, where G(k) is the length of the optimal Golomb ruler with k marks: G(10) = 55, G(11) = 72, G(12) = 85, G(13) = 106 (OEIS A003022).

## What to compute

For k = 10, 11, 12, 13 and every D from k − 1 up to G(k):

- g(k, D), with one witness set A attaining it;
- the column s(k, n) for k ≤ n ≤ G(k) + 1, and its thresholds: for each value v taken by s(k, ·), the least n with s(k, n) ≥ v;
- at each threshold, the number of sets A ⊆ {0, …, n − 1} with min A = 0, max A = n − 1, |A| = k and |A + A| = s(k, n) (count a set and its reflection D − A separately, and say so).

Equivalently, for each loss L = C(k+1, 2) − v, the least diameter of a k-set with |A + A| ≥ C(k+1, 2) − L.

## Published values to validate against

- k = 10 (de la Cuesta, Erdős Problem a Day submission d74hge): s(10, n) = 2n − 1 for n ≤ 21; s(10, n) = 52 for 40 ≤ n ≤ 46, 53 for 47–50, 54 for 51–55 and 55 from n = 56. At the thresholds n = 40, 47, 51 and 56 there are 2 maximizers each (a set and its reflection).
- All k and n ≤ 37 (the Erdős Problem a Day report for #840), for example s(11, 37) = 59, s(12, 37) = 64, s(13, 37) = 69.
- Saturation: s(k, G(k) + 1) = C(k+1, 2) and s(k, G(k)) < C(k+1, 2).

## Output format

One file per k, `out/k{k}.txt`, with one line per D:

    D g witness a_1 a_2 … a_k count

where `count` is the number of maximizers for that exact D (both orientations), or `-` if not computed. Lines sorted by D.
