# Claims to check: Erdős problem 667, a restricted Ramsey function

Problem #667 concerns H(n; p, q), the largest m such that every graph on n vertices in which every set of p vertices spans at least q edges contains a clique K_m.

## Definition used

A graph G is **(p,q)-dense** if every set of p vertices spans at least q edges of G. For m ≥ 1,

    N_{p,q}(m) = the least n such that every (p,q)-dense graph on n vertices contains K_{m+1}.

The property "(p,q)-dense and K_{m+1}-free" is closed under induced subgraphs, so N_{p,q}(m) = N exactly when some (p,q)-dense K_{m+1}-free graph on N − 1 vertices exists and none on N vertices exists. H(n;p,q) ≥ m + 1 exactly when n ≥ N_{p,q}(m). For q = 1 this is the Ramsey number R(p, m+1).

## Claims

`claims/claims.txt` has one line per claimed cell:

    p q m N count witness

- N = N_{p,q}(m);
- count = the number of (p,q)-dense K_{m+1}-free graphs on N − 1 vertices, up to isomorphism;
- witness = one such graph on N − 1 vertices, in graph6 format.

There are 160 cells, for p = 5, 6, 7 and 3 ≤ q ≤ C(p−1, 2) + 1, from m = 2 up to a point that depends on (p, q). Some long chains (q = 7 for p = 5, q = 11 for p = 6, q = 16 for p = 7) go up to m = 26 or 27.

## Evidence offered

- The witnesses in `claims/claims.txt` (lower bounds N_{p,q}(m) ≥ N).
- The upper bounds and the counts come from exhaustive computations by two separately written programs (one of them gives no counts), which agree on every cell they both decide. No code is given to you.

## What to try

Try to refute any claim. Anything that breaks one counts:

- a witness that is not (p,q)-dense, contains K_{m+1}, or does not have N − 1 vertices;
- a (p,q)-dense K_{m+1}-free graph on N vertices for some claimed cell (search for one by any method);
- an exact value or a count that your own exhaustive computation, written from scratch, finds to be different (reproduce as many cells as you can, as high as you can);
- a disagreement with a value known in the literature (for example R(5,3) = 14, R(K₅ − e, K₃) = 11).
