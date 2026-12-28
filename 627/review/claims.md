# Claims to examine (Erdős problem 627)

Graphs are finite and simple. ω, α and χ are the clique, independence and chromatic numbers. I_s is an independent set of size s. f(n) is the maximum of χ(G)/ω(G) over graphs on n vertices. N(3,7) is the least order of a K4-free graph with χ ≥ 7.

Known (Zenodo 10.5281/zenodo.25513176): N(3,7) ≥ 22, f(n) = 5/2 for 22 ≤ n ≤ 26.

**Claim 1 (consequence).** If no K4-free graph on 22 vertices has χ ≥ 7, then N(3,7) ≥ 23 and f(27) = 5/2.

**Claim 2 (reduction).** Suppose G is a K4-free graph on 22 vertices with χ(G) ≥ 7. Then there is one that is also maximal K4-free (every added edge creates a K4). For it, call (+) the property that any two non-adjacent vertices have a common neighbour.

- (a) α(G) ≥ 4, and for any independent set I the graph G − I satisfies (+) and χ(G − I) ≥ 6.
- (b) If α(G) = 4, take I = I_4. Then K = G − I has 18 vertices, χ ≥ 6, α ≤ 4 and (+), and is a spanning subgraph of a maximal K4-free graph M on 18 vertices with χ(M) ≥ 6 and α(M) = 4. K can be reached from M by removing edges one at a time so that every intermediate graph also has χ ≥ 6, α ≤ 4 and (+).
- (c) For an independent set I_4 of M, H = M − I_4 has 14 vertices, χ ≥ 5, α ≤ 4 and (+). If α(H) = 3 then H is one of the 130,816 Ramsey graphs for (4,4;14). If α(H) = 4 then H − I_4 is one of the K4-free graphs J on 10 vertices with χ ≥ 4 and α ≤ 4.
- (d) If α(G) = 5, G − I_5 has 17 vertices, χ ≥ 6, α ≤ 5 and (+), and the same steps go through maximal graphs on 17 vertices, including those with α ≤ 4, and through 12 vertices.
- (e) If α(G) ≥ 6, G − I_6 has 16 vertices and χ ≥ 6, and it is one of the two Ramsey graphs for (4,4;16).

**Claim 3 (first program).** `../main18/extend.cpp` (mode `deepen`, called by `../main18/run.sh`) lists, up to isomorphism, every maximal K4-free M on 18 vertices with χ ≥ 6 and α = 4 that has an independent I_4 with α(M − I_4) = 4, starting from all J on 10 vertices. A graph H = J + I_4 is kept only if the added I_4 has the largest (degree sum, then sum of squared degrees) among all independent 4-sets of H, ties included. Together with the extension of the (4,4;14) graphs this gives all M of (c). `../layers/shrink.cpp`, driven by `../layers/shrink_all.sh`, then gives every K of (b), and `../layers/finish.cpp` every maximal K4-free G = K + I_4 with χ ≥ 7 and α = 4.

**Claim 4 (second program).** `../second/` (see its `SPEC.md` and `NOTES.md`) does the same with separately written code: `two_layer_search`, `extend_by_independent_set`, `remove_one_edge` with `closure.sh`, and `branches.sh` for (d) and (e).

**Claim 5 (comparison).** `../chain/compare.sh` reports EQUAL only if two files contain the same graphs up to isomorphism.
