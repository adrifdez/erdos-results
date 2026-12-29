# Second program for SPEC.md: exhaustive generation

This folder computes N_{p,q}(m) for the restricted Ramsey function of `../SPEC.md` by generating,
for each (p, q, m), every (p,q)-dense K_{m+1}-free graph up to isomorphism, one vertex at a time.
It was written from the specification alone.

## Files

| File | Role |
| --- | --- |
| `gen667.c` | Generator: extends one level to the next by canonical augmentation; also canonical forms, automorphism sums, from-scratch checks and self-checks of its subroutines. |
| `nautymin.h` | Declarations of the three nauty 2.8.8 entry points used (`densenauty`, its option and statistics blocks); the server has the library `libnautyL1` (WORDSIZE 64, MAXN 64) but no header. |
| `level.sh` | Computes level n from level n − 1 with up to 8 workers, with a time limit and a size limit. |
| `cell.sh` | Runs one (p, q, m) without limits (used by the tests). |
| `run.sh` | Full run (short lane, 8 processes, resumable). |
| `brute.c`, `brutecheck.sh` | Brute force over all 2^C(n,2) labelled graphs, compared with Σ n!/|Aut G| over the generated classes. |
| `tests.sh` | The whole validation suite. |
| `check.py` | Checks every extremal graph from the definition and says which are complements of disjoint unions of cliques and 5-cycles. |
| `out/` | Written by the full run of `run.sh`: `table.txt`, `extremal/`, `sizes/`, `undecided.txt`, `check.txt`, `run.log`. |
| `measured/` | The same files from the timed test runs described below (about 42 minutes on 8 cores in total), a subset of what the full run computes; also `tests_summary.txt` (last run of `tests.sh`) and `brute_n8.txt` (the n = 8 brute-force checks). |

Build: `gcc -O3 -march=native -o gen667 gen667.c -l:libnautyL1-2.8.8.so` (done by `run.sh` and `tests.sh`).

## Notation

For fixed p, q, m let C_n be the set of graphs on n vertices that are (p,q)-dense (every p-set spans at least
q edges) and contain no K_{m+1}. F always denotes the complement of G, e(T) the number of edges of G inside T,
deg the degree in G and degF = n − 1 − deg the degree in F.

## Method

Level 1 is the one-vertex graph. Level n is obtained from a list L_{n−1} holding exactly one graph of every
isomorphism class of C_{n−1}: for each parent H in the list and each admissible set S ⊆ V(H), the child H + S
gets a new vertex v adjacent exactly to S. A child is kept only if v is in a canonically chosen orbit
(McKay's canonical augmentation); kept children are written as nauty canonical graph6 strings.
N_{p,q}(m) is the first n with an empty level; level N − 1 is the list of extremal graphs.

Each level is computed in one of two modes, chosen per level by `gen667 choose` (smaller mean of the minimum
degree of G or of F over the parents). Any choice is valid, because the proof below is for one level at a time.

* **mode s**: v must have minimum degree in G. The search builds S.
* **mode a**: v must have maximum degree in G (minimum degree in F). The search builds A = V(H) \ S.

The acceptance rule for a child X = H + S (n vertices, v = n − 1): let M be the set of vertices of extreme
degree (minimum in mode s, maximum in mode a); v must be in M. Among M let M2 be the vertices with largest
σ(x) = Σ_{y ∈ N(x)} deg(y); v must be in M2. If |M2| = 1 the child is accepted. Otherwise nauty computes the
canonical labelling of X with the ordered partition (M2 | rest) and its orbits; let w be the vertex of M2 that
gets canonical label 0. The child is accepted iff v and w are in the same orbit.

## Proof that each level is complete and has no repetitions

**Lemma 1 (heredity).** If X ∈ C_n and u ∈ V(X) then X − u ∈ C_{n−1}.
Every p-set and every (m+1)-set of X − u is one of X.

**Lemma 2 (local test).** Let H ∈ C_{n−1}, S ⊆ V(H) and X = H + S. Then X ∈ C_n iff
(i) S spans no K_m in H, and (ii) e(T) + |S ∩ T| ≥ q for every (p−1)-set T ⊆ V(H).
A K_{m+1} of X not inside H contains v, and its other m vertices are a K_m inside S. A p-set of X not inside
H is T ∪ {v} with |T| = p − 1, and it spans e(T) + |S ∩ T| edges. Sets inside H are fine because H ∈ C_{n−1}.

Condition (ii) only bites for the sets with e(T) ≤ q − 1. In terms of A = V(H) \ S it reads
|A ∩ T| ≤ c(T) := e(T) + p − 1 − q, and condition (i) reads: A meets every m-clique of H.

**Lemma 3 (listing sparse sets).** `sparse_rec` lists every k-subset T of V(H) with e(T) ≤ θ exactly once.
It adds vertices in increasing order. At a partial set T' with r vertices still to add from the candidate set C
it drops a candidate w if e(T') + |N(w) ∩ T'| > θ (every completion through w has at least that many edges), and
it drops the node when 2e(T') + r(r−1) + (sum of the r smallest values of 2|N(w) ∩ T'| − min(f_w, r−1)) > 2θ,
where f_w = |N_F(w) ∩ C|. This is a valid lower bound: for the added set R ⊆ C,
e(T' ∪ R) = e(T') + Σ_{w∈R} |N(w) ∩ T'| + C(r,2) − e_F(R), and
e_F(R) = ½ Σ_{w∈R} deg_{F[R]}(w) ≤ ½ Σ_{w∈R} min(f_w, r−1).
Nothing else is pruned, so the list is complete. (`gen667 listcount` compares the list with plain enumeration;
see Validation.)

**Lemma 4 (the search finds each admissible S exactly once).** Call S admissible for H if H + S ∈ C_n and v
satisfies the degree rule of the mode: in mode s, |S| ≤ deg(x) for x ∉ S and |S| ≤ deg(x) + 1 for x ∈ S;
in mode a the same with degF and A. The search calls `try_child` exactly once for each admissible S and for
no other set.

*Mode s.* The constraint list is every (p−1)-set T with e(T) ≤ q − 1, with demand d(T) = q − e(T) (Lemma 3 with
θ = q − 1), so by Lemma 2 the child is in C_n iff S has no K_m and meets each listed T in at least d(T) vertices.
A node is a pair (S, X) of chosen and excluded vertices; the claim is that the subtree of (S, X) produces
exactly the admissible S* with S ⊆ S* and S* ∩ X = ∅. The cap
cap(S) = min(min_x deg(x) + 1, min_{x∈S} deg(x) + 1) is an upper bound for |S*| by the degree rule.
The node returns early only if some listed T still needs more vertices than cap(S) − |S| or than T has free
vertices, and then no such S* exists. If some T is unsatisfied, the search takes one such T (the one with least
slack) and branches on y = the smallest vertex of S* ∩ T among the free ones: branch y adds y and excludes the
free vertices of T below y. Every S* lies in exactly one branch, because S* meets T in a free vertex (it satisfies
T and S does not) and the smallest such vertex is unique. A branch is skipped only if adding y creates a K_m
in S ∪ {y} or breaks the cap, both of which then also hold for S* ⊇ S ∪ {y}; the loop stops when fewer free
vertices of T than still needed remain at or above y, where S* cannot have its smallest one. When no listed T is
unsatisfied, every superset of S inside the free vertices satisfies the density condition, and `extend_s`
enumerates these supersets once each (vertices added in increasing order), skipping only additions that create a
K_m or break the cap; both properties pass to subsets, so no admissible set is skipped. At every such set the
remaining part of the degree rule (|S| ≤ deg(x) for x ∉ S) is tested before `try_child`.

*Mode a.* With cap_a = min_x degF(x) + 1 ≥ |A| (degree rule), the list is every (p−1)-set T with
e(T) ≤ q − p + cap_a and bound c(T) = e(T) + p − 1 − q; any other T has c(T) ≥ cap_a ≥ |A ∩ T| and cannot be
violated. These are upper bounds on A, so they are tested whenever a vertex y enters A (only the sets through y
change) and a violation is never undone by adding vertices. The clique condition is a covering condition:
at a node (A, X) the search returns if some m-clique of G lies inside X (it can never be met), otherwise it looks
for an m-clique K disjoint from A; if there is one, every admissible A* ⊇ A avoiding X meets K in a free vertex,
and the search branches on the smallest one exactly as in mode s. If there is none, every superset of A satisfies
the clique condition and `extend_a` enumerates the supersets once each, testing the upper bounds and the cap.

**Lemma 5 (the canonical orbit is an isomorphism invariant).** For a child X let O(X) be the Aut(X)-orbit of w
(defined in Method; when |M2| = 1, O(X) = M2). If φ: X → Y is an isomorphism then φ(O(X)) = O(Y).
M and M2 are defined from degrees, so φ(M2(X)) = M2(Y) and every automorphism fixes M2 setwise; hence the
orbits nauty reports for the partition (M2 | rest) are the orbits of the full group Aut(X). nauty's canonical
labelling c satisfies c_X(X) = c_Y(Y) =: Z for the coloured graphs, so σ = c_Y φ c_X^{-1} is an automorphism of
Z and c_Y^{-1} σ c_Y ∈ Aut(Y) maps w(Y) = c_Y^{-1}(0) to φ(w(X)). So φ(w(X)) ∈ O(Y).

**Theorem.** If L_{n−1} has exactly one graph of each isomorphism class of C_{n−1}, the output L_n has exactly
one graph of each isomorphism class of C_n.

*Every class appears.* Let X ∈ C_n and u ∈ O(X). By Lemma 1, X − u ∈ C_{n−1}, so some H ∈ L_{n−1} and an
isomorphism ψ: X − u → H exist. With S = ψ(N_X(u)), ψ extended by u ↦ v is an isomorphism X → H + S that maps u
to v, so v ∈ O(H + S) ⊆ M2 ⊆ M by Lemma 5. Hence S is admissible, the search reaches it (Lemma 4), the child is
accepted and its class is written (or was already written for the same parent).

*No class appears twice.* Let H + S and H' + S' be accepted and isomorphic via φ. By Lemma 5,
φ(v) ∈ O(H' + S'), which also contains v', so some automorphism α of H' + S' has α(φ(v)) = v'. Then α∘φ maps
H = (H + S) − v isomorphically onto H' = (H' + S') − v', so H and H' are the same entry of L_{n−1}, and
γ = (α∘φ)|_H is an automorphism of H with γ(S) = S'. If Aut(H) is trivial then S = S', and Lemma 4 says that S
was produced once. If Aut(H) is not trivial, the canonical forms of all children accepted from H are kept in a
hash set and repeats are dropped.

**Corollary.** By induction from L_1, every level is complete and free of repetitions. If level N is empty then
C_N is empty, i.e. every (p,q)-dense graph on N vertices contains K_{m+1}; level N − 1 is non-empty, so by
Lemma 1 every level below N is non-empty, and N_{p,q}(m) = N. The extremal graphs are exactly level N − 1,
listed once per isomorphism class, and the witness in `table.txt` is its first line.

The generator works with 64-bit adjacency rows, so n ≤ 64; a cell whose level 64 is non-empty is reported as
undecided.

## Validation (`tests.sh`, all passed; output in `measured/tests_summary.txt`)

* Canonical forms equal those of `nauty-labelg` on 6000 random graphs with 1 to 64 vertices and are invariant
  under random relabelling (this also checks the hand-written nauty declarations).
* The clique search and the sparse-set listing agree with plain enumeration on 1200 random graphs.
* With vacuous conditions the generator reproduces the number of graphs on n ≤ 9 vertices
  (1, 2, 4, 11, 34, 156, 1044, 12346, 274668), of triangle-free graphs on n ≤ 11 vertices and of K4-free graphs on
  n ≤ 10 vertices (`nauty-geng -t`, `nauty-geng -k`), in both modes and in the check mode without canonical
  augmentation (`S`, `A`: every valid child is canonized and the level is deduplicated with `sort -u`).
* SPEC values: R(3,4) = 9 and R(5,3) = 14 with the known numbers of (3,4)- and (3,5)-graphs per order
  (1 2 3 6 9 15 9 3 and 1 2 3 7 13 32 71 179 290 313 105 12 1, a unique graph on 13 vertices),
  R(K5 − e, K3) = 11, R(K6 − e, K3) = 17 and N_{4,3}(m) = 3m + 1 for m = 2, 3, 4, in both modes.
* Brute force over all labelled graphs: for every p = 3..7, q = 0..C(p−1,2)+1, m = 2, 3, 4 and both modes
  (270 combinations) the number of labelled graphs in C_n for n ≤ 7 equals Σ n!/|Aut| over the generated list;
  48 of these combinations (24 (p,q,m) in both modes) were also checked for n = 8 (`WITH_N8=1`). The generator
  ran in paranoid mode there, re-checking every child against the definition.
* Modes s and a give identical lists (as sets of canonical graph6 strings) at every level of ten complete cells,
  and canonical augmentation agrees with the deduplicated check mode on three complete cells.
* `check.py --self-test` compares its own tests with plain enumeration on 3000 random graphs.

## Running

`run.sh` is the short-lane job. From its folder it compiles the generator and works through passes given by
`PASSES` (default `1000000:120 8000000:600 30000000:2400`, meaning size limit per level : cumulative seconds per
cell). In each pass it goes through m = 2, 3, … and, for each m, through every p ∈ {5,6,7} and
3 ≤ q ≤ C(p−1,2)+1 still active. A cell becomes undecided when a level has more graphs than the size limit
(a worker stops as soon as its share passes SIZE_LIMIT / 8), when it has used its cumulative time, or when a level
at 64 vertices is non-empty; that (p, q) is then dropped for the rest of the pass, and the next pass resumes the
cell from its last complete level with larger limits. `BUDGET_SECONDS` (default 9000) stops the run; a rerun
resumes. State lives in `work/` (one folder per cell, one file per level, written atomically), results in `out/`.
At most 8 worker processes run at a time. Any failure exits non-zero; at the end `check.py` checks every extremal
graph and its failure also exits non-zero.

Outputs: `out/table.txt` with lines `p q m N count witness_graph6`; `out/extremal/p{p}_q{q}_m{m}.g6`;
`out/sizes/p{p}_q{q}_m{m}.txt` with lines `n graphs mode seconds`; `out/undecided.txt` with the reason, the
largest complete level and the lower bound for N; `out/check.txt`.

## Results of the timed test runs (`measured/`)

Three runs of `run.sh`, each stopped by `BUDGET_SECONDS=840`, on the same work folder:
pass `1000000:120` (no m cap), then `8000000:600:20`, then `30000000:800:4` restricted to (7,7), (6,6), (7,10).
141 cells were decided, every extremal graph passed `check.py`, and 26 pairs (p, q) stopped at an undecided cell.
N_{p,q}(m), with the number of extremal graphs in brackets; `*` marks the cells where no extremal graph is the
complement of a disjoint union of cliques and 5-cycles:

| p,q | decided | first undecided |
| --- | --- | --- |
| 5,3 | m2: 9 (6), m3: 14 (20)* | m4: N ≥ 12 |
| 5,4 | m2: 9 (1), m3: 13 (1), m4: 17 (3) | m5: N ≥ 13 |
| 5,5 | m2: 7 (2), m3: 10 (7), m4: 14 (2)*, m5: 17 (389)* | m6: N ≥ 15 |
| 5,6 | N = 3m + 1 with 1 graph for m = 2..8 | m9: N ≥ 18 |
| 5,7 | m2: 5 (7); N = 2m + 1 with ⌊m/2⌋ + 1 graphs for m = 3..22 | m23: N ≥ 42 (budget) |
| 6,3 | m2: 12 (2)* | m3: N ≥ 12 |
| 6,4 | m2: 11 (7) | m3: N ≥ 12 |
| 6,5 | m2: 11 (1), m3: 16 (2) | m4: N ≥ 12 |
| 6,6 | m2: 9 (7), m3: 14 (2)* | m4: N ≥ 13 |
| 6,7 | m2: 9 (2), m3: 13 (6), m4: 17 (57) | m5: N ≥ 13 |
| 6,8 | N = 4m + 1 with 1 graph for m = 2..5 | m6: N ≥ 14 |
| 6,9 | N = 3m + 1 with 1 graph for m = 2..6 | m7: N ≥ 15 |
| 6,10 | m2: 6 (14), m3: 9 (1), m4: 11 (4), m5: 14 (1), m6: 16 (5), m7: 19 (1), m8: 21 (6), m9: 24 (1) | m10: N ≥ 19 |
| 6,11 | m2: 6 (14); N = 2m + 2 with 1 graph for m = 3..22 | — |
| 7,3 | m2: 17 (1)* | m3: N ≥ 12 |
| 7,4 | m2: 14 (9)* | m3: N ≥ 12 |
| 7,5 | m2: 13 (10) | m3: N ≥ 12 |
| 7,6 | m2: 13 (1) | m3: N ≥ 12 |
| 7,7 | m2: 11 (22) | m3: N ≥ 13 |
| 7,8 | m2: 11 (8), m3: 16 (2516) | m4: N ≥ 12 |
| 7,9 | m2: 11 (2), m3: 16 (6) | m4: N ≥ 12 |
| 7,10 | m2: 11 (1), m3: 16 (1) | m4: N ≥ 14 |
| 7,11 | m2: 9 (2), m3: 13 (8), m4: 17 (99) | m5: N ≥ 13 |
| 7,12 | N = 4m + 1 with 1 graph for m = 2..4 | m5: N ≥ 14 |
| 7,13 | m2: 7 (38), m3: 10 (9), m4: 13 (38), m5: 16 (266) | m6: N ≥ 15 |
| 7,14 | m2: 7 (38), m3: 10 (2), m4: 13 (3), m5: 16 (3), m6: 19 (4), m7: 22 (4) | m8: N ≥ 16 |
| 7,15 | m2: 7 (38); N = 3m + 1 with 1 graph for m = 3..10 | m11: N ≥ 20 |
| 7,16 | m2: 7 (38); N = 2m + 2 with 1 graph for m = 3..22 | — |

When N = p, level N − 1 has fewer than p vertices, so every K_{m+1}-free graph on p − 1 vertices is extremal
(for example the 38 triangle-free graphs on 6 vertices for p = 7, m = 2).

## Costs and estimate for the full run

All timings are wall-clock seconds with 8 workers on cores shared with other jobs.

* Per parent the cost is dominated by listing the constraint sets and by the search. On p = 7, q = 8, m = 3,
  level 12 → 13 (2 751 528 parents, 1 983 999 children) takes 28 s in mode a and 52 s in mode s
  (about 75 µs per parent in mode a). Writing a level grows at about 10–15 µs per output graph
  (level 10 → 11 of (6,3,3): 44.7 million graphs in about 60 s).
* Pass 1 (`1000000:120`) decided 136 cells in 836 s; the three densest pairs (5,7), (6,11), (7,16) reached m = 22
  and cost 10–90 s per cell at m ≈ 21, growing by roughly 1.3 per step in m.
* Pass 2 (`8000000:600`) decided (6,5,3), (7,8,3), (5,4,4), (6,7,4), (6,8,5) in 843 s and was stopped at m = 6.
  A cell that blows up is abandoned within seconds to a minute once a worker passes its share of the limit.
* With the 30 000 000 limit, (7,7,3) and (6,6,4) passed the limit at n = 12 after 82 s and 73 s, and (7,10,4)
  at n = 13 after 205 s (its level 12 has 26 899 989 graphs). The cells that are still undecided grow by a factor
  of 3–30 per level at the point where they stop, so their peaks are far beyond what fits.

Estimate for `run.sh` with the defaults (`1000000:120:14 8000000:600:20 30000000:2400:40`,
`BUDGET_SECONDS=9000`): pass 1 about 500 s, pass 2 about 1600 s, then pass 3 spends roughly 2000–3000 s
re-trying the hard cells at the 30 million limit (a few may close; most will not) and the rest of the budget on
the densest pairs beyond m = 20, probably to m ≈ 26–30 before the budget ends. Expect around 150–175 decided
cells, with the same first undecided m as in `measured/` for most pairs. A rerun resumes from `work/`.
Disk: a level of 30 million graphs on 13 vertices is about 450 MB; the run stops with an error if less than
`MIN_FREE_GB` (4) is free.
