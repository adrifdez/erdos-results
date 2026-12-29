# Specification: a restricted Ramsey function

For integers p ≥ 3, q ≥ 1 and m ≥ 1, call a graph G **(p,q)-dense** if every set of p vertices spans at least q edges of G. Define

    N_{p,q}(m) = the least n such that every (p,q)-dense graph on n vertices contains a clique K_{m+1}.

Equivalently, in the complement F of G: every p-set spans at most C(p,2) − q edges of F, and N_{p,q}(m) is the least n such that every such F on n vertices has an independent set of size m + 1. (H(n;p,q), the largest m such that every (p,q)-dense graph on n vertices contains K_m, satisfies H(n;p,q) ≥ m + 1 exactly when n ≥ N_{p,q}(m).)

For q = 1 this is the Ramsey number R(p, m+1); for q = 2 it is R(K_p − e, K_{m+1}).

## What to compute

For p = 5, 6, 7 and every 3 ≤ q ≤ C(p−1, 2) + 1, the values N_{p,q}(m) for m = 2, 3, 4, … as far as the method allows within the time budget you are given, each with:

- a witness: a (p,q)-dense graph on N − 1 vertices with no K_{m+1} (graph6 format);
- a proof that no (p,q)-dense graph on N vertices is K_{m+1}-free;
- the number of (p,q)-dense K_{m+1}-free graphs on N − 1 vertices up to isomorphism, where the method gives it.

Also say, for each (p, q) and m, whether some extremal graph (on N − 1 vertices) is the complement of a disjoint union of cliques and 5-cycles.

## Values to validate against

- R(5,3) = 14, R(K_5 − e, K_3) = 11, R(K_6 − e, K_3) = 17 (q = 1, 2 checks).
- p = 4, q = 3: H(n;4,3) = ⌈n/3⌉ for n ≤ 15, so N_{4,3}(m) = 3m + 1 for m ≤ 4.

## Output format

One line per (p, q, m) in `out/table.txt`:

    p q m N count witness_graph6

with `count` the number of non-isomorphic extremal graphs on N − 1 vertices, or `-` if not computed.
