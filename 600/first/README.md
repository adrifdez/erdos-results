# Program 1: M_k(n) by SAT with DRAT proofs

M_k(n) is the largest number of edges of a graph on n vertices in which every edge lies in at least 1 and at most k triangles. Erdős problems #80 and #600 use e(n, r) = M_{r-1}(n) + 1. The target is M_3(16).

For given n, k, E the program either finds a graph on n vertices with at least E edges and every book size in [1, k], or proves that none exists. It splits the question into cases, writes one CNF per case, solves each with CaDiCaL, checks every UNSAT answer with drat-trim, and checks every SAT answer with a separate checker. A claim M_k(n) = M consists of a checked witness with M edges and a full run at E = M + 1 in which every case is UNSAT with a verified proof.

The CNF asks for at least E edges, not exactly E, so no monotonicity argument is needed: "every case UNSAT at E" means "no graph on n vertices with at least E edges has all book sizes in [1, k]".

## Files

| File | Role |
|---|---|
| `encode.py` | CNF for one case (deterministic: the same arguments give the same file, byte for byte). |
| `cases.py` | List of cases for (n, k, E), and the cases removed by Lemmas L1 to L3 with the arithmetic. |
| `solve_case.py` | One case: encode, CaDiCaL with a DRAT proof, drat-trim, hashes, witness decoding and checking. Writes `cases/<case>.json`. |
| `run.sh` | Whole run for (n, k, E), in parallel, resumable. |
| `summarize.py` | Verdict of a run, `summary.txt` and `table.tsv` (one row per case with times, sizes and SHA-256). |
| `check_graph.py` | Witness checker, written from the definition; shares no code with the encoder. |
| `lsearch.c` | Local search for witnesses (simulated annealing on edge flips). |
| `brute.c` | Exhaustive search for small n: all labelled graphs for n ≤ 8, all graphs from `nauty-geng` for n = 9, 10. |
| `plant.py` | Puts a given graph into its case CNF (as unit clauses) to test that the encoding accepts it, and that it refuses a damaged copy. |
| `controls.py` | All controls; prints one PASS or FAIL line each and a total. |

## Running

From this folder (CaDiCaL and drat-trim must be on the PATH, or given by the environment variables `CADICAL` and `DRAT_TRIM`):

```
bash run.sh 16 3 65
JOBS=8 bash run.sh 16 3 65
bash run.sh
```

Without arguments `run.sh` reads `run.conf` (here N=16, K=3, E=65, JOBS=7, the settings of the n = 16 run), so the folder can be run unattended as it is. `JOBS` is the number of cases solved at the same time (default 8; each case is one CaDiCaL or drat-trim process, single-threaded).

Everything goes to `runs/n16_k3_E65/` (or `$RUN`): `cases.txt`, `excluded.txt`, `order.txt`, `progress.log`, `cases/*.json`, `logs/*.drat-trim.log`, `proofs/*.drat.xz` (proofs up to 4 MB, compressed), `witness/*.txt`, `summary.txt`, `table.tsv`. Proofs larger than `KEEP_PROOF_BYTES` (default 4 MiB) are deleted after drat-trim has checked them; their size and SHA-256 stay in the case record. A case whose record says `UNSAT_VERIFIED` or `SAT_CHECKED` is skipped when the run is started again, so an interrupted run is resumed by launching the same command. Before each case the script waits while less than `MIN_FREE_GB` (default 3) is free.

Other settings: `SOLVE_TIMEOUT` (seconds per case, default none), `STOP_ON_SAT=1` (skip the remaining cases once a witness has been found), `SPLIT_INNER_UP_TO_D=d` (split by m every kept D ≤ d instead of only the smallest one; see "The cases"), `SPLIT_OUTER_UP_TO_D=d` (split every case with D ≤ d further by the number j of edges among the non-neighbours of vertex 0; see "Optional split"), `NO_LEMMAS=1` (also run the cases removed by Lemmas L1 to L3), `CADICAL` and `DRAT_TRIM` (paths of the tools; by default `cadical` and `drat-trim` on the PATH).

`run.sh` does not pin cores itself. Our tests and the n = 16 run used 8 cores of a shared 28-core server, under `taskset -c 0-7 nice -n 10`.

Controls: `python3 controls.py --jobs 8` (all), or `--only small`, `--only published checker planted proof`.

## Notation

V = {0, …, n−1}. For a graph G on V: N(v) is the neighbourhood, deg(v) = |N(v)|, Δ(G) the maximum degree. For an edge uv, the book size is b(uv) = |N(u) ∩ N(v)|, the number of triangles containing uv. t(v) is the number of edges inside N(v), which is the number of triangles containing v. G is *good* (for k) if 1 ≤ b(uv) ≤ k for every edge uv. M_k(n) is the largest number of edges of a good graph on V.

**Fact 1.** If a ∈ N(v), then b(va) is the degree of a in the induced graph G[N(v)]. Hence, in a good graph, every vertex of G[N(v)] has degree in [1, min(k, deg(v) − 1)], and by the handshake lemma ⌈deg(v)/2⌉ ≤ t(v) ≤ ⌊min(k, deg(v) − 1)·deg(v)/2⌋.

*Proof.* The common neighbours of v and a are exactly the neighbours of a inside N(v). ∎

**Fact 2.** If uv is an edge of a good graph, then deg(u) + deg(v) ≤ n + k.

*Proof.* N(u) ∪ N(v) ⊆ V, so n ≥ |N(u) ∪ N(v)| = deg(u) + deg(v) − b(uv) ≥ deg(u) + deg(v) − k. ∎

## The cases

Write A = {1, …, D} and B = {D+1, …, n−1}. A case is (D) or (D, m), optionally with a further j. Its *case predicate* on graphs G on V is the conjunction of

- (P1) G is good;
- (P2) G has at least E edges;
- (P3) N(0) = A;
- (P4) Δ(G) ≤ D;
- (P5, only in cases (D, m)) G[A] has exactly m edges (so t(0) = m);
- (P6, only in cases (D, m)) every vertex v ≠ 0 with deg(v) = D has t(v) ≤ m;
- (P7) for every i such that i and i+1 both lie in A or both lie in B: row i of the adjacency matrix is lexicographically at least row i+1, comparing the columns w ∈ V \ {i, i+1} in increasing order, with 1 > 0;
- (P8, only with the optional split) G[B] has exactly j edges.

**Lemma L1.** If G is good with at least E edges and Δ(G) = D, then nD ≥ 2E.

*Proof.* 2E ≤ Σ deg(v) ≤ nD. ∎

**Lemma L2.** If G is good with at least E edges, Δ(G) = D and deg(v0) = D, then 2E ≤ D + D·min(D, n+k−D) + (n−1−D)·min(D, n−2).

*Proof.* Split V into v0, its D neighbours and the n−1−D other vertices. deg(v0) = D. A neighbour a of v0 has deg(a) ≤ D and, by Fact 2 applied to the edge v0a, deg(a) ≤ n + k − D. Any other vertex is adjacent neither to itself nor to v0, so its degree is at most min(D, n−2). Sum the degrees. ∎

**Lemma L3.** If G is good and deg(v0) = D, then ⌈D/2⌉ ≤ t(v0) ≤ ⌊min(k, D−1)·D/2⌋.

*Proof.* Fact 1. ∎

`cases.py` keeps every D = 1, …, n−1 allowed by L1 and L2. Let D_0 be the smallest of them. Each kept D ≤ D_0 is split into the cases (D, m) for every m from 0 to C(D, 2) allowed by L3; each kept D > D_0 is a single case (D). (The threshold can be changed with `SPLIT_INNER_UP_TO_D`; any threshold is covered by the proofs below. Splitting by m pays off only at the smallest D, where the graphs are nearly regular: for n = 16, k = 3, E = 65 the case D = 10 takes 38 s unsplit but more than 100 s summed over m.) With the optional split, each case with D ≤ `SPLIT_OUTER_UP_TO_D` is further split into j = 0, …, C(n−1−D, 2). The excluded values go to `excluded.txt` with the inequality that excludes them.

**Lemma 3 (lexicographic order and adjacent transpositions).** Let S(G) be the string of the upper triangle of the adjacency matrix read row by row: x(0,1), x(0,2), …, x(0,n−1), x(1,2), …, x(n−2,n−1). For 1 ≤ i ≤ n−2 let τ be the transposition of i and i+1 and G^τ the relabelled graph (uv ∈ G^τ iff τ(u)τ(v) ∈ G). Then S(G) ≥ S(G^τ) lexicographically if and only if row i of G is lexicographically at least row i+1 in the sense of (P7).

*Proof.* G^τ(u, v) = G(τu, τv). Positions of S that involve neither i nor i+1, and the position (i, i+1), hold the same bit in both strings. The other positions come in couples, one for each w ∉ {i, i+1}: p_w, the position of the pair {w, i}, and q_w, the position of {w, i+1}; G^τ has at p_w the bit that G has at q_w, and vice versa. So the strings can only differ inside a couple whose two bits differ, that is, at a w with G(i, w) ≠ G(i+1, w). Let w* be the least such w. If there is none, the strings are equal and so are the rows, and both sides hold. If w* < i, the positions (w*, i) and (w*, i+1) are adjacent in row w* of the matrix, after every position of a couple with smaller w and before every position of a couple with larger w; so the first difference is at p_w* = (w*, i), where S(G) has G(w*, i) and S(G^τ) has G(w*, i+1). If w* > i+1, every couple with w < i agrees, the position (i, i+1) agrees, and the positions (i, w) with i+1 < w < w* agree, so the first difference is at p_w* = (i, w*) in row i, where S(G) has G(i, w*) and S(G^τ) has G(i+1, w*). In both cases S(G) > S(G^τ) exactly when G(i, w*) = 1 and G(i+1, w*) = 0, that is, when row i > row i+1 in the order of (P7). ∎

**Theorem 1 (the case split is exhaustive).** If some good graph G on n vertices has at least E edges, then some relabelling of G satisfies the predicate of some listed case.

*Proof.* Let D = Δ(G); L1 and L2 hold for D, so D is kept. Among the vertices of degree D choose v0 with the largest t(v0), and put m = t(v0); if D ≤ D_0 (or the chosen threshold), L3 holds for m, so (D, m) is listed, otherwise (D) is. Relabel by any bijection that sends v0 to 0, N(v0) onto A and the other vertices onto B; call the result G1. G1 satisfies P1 to P4, and P5 and P6 for this m: P1, P2 and P4 do not depend on the labelling, P3 holds by construction, P5 because the edges inside A are the edges inside N(v0), P6 because v0 has the largest t among the vertices of degree D. Let H be the group of permutations of V that fix 0, map A onto A and map B onto B. Every σ ∈ H preserves P1 to P6 and P8: σ fixes 0 and maps A onto A, so N(0) stays A, edges inside A stay inside A and edges inside B stay inside B, and degrees and t are invariant under relabelling. Among the finitely many graphs σ(G1), σ ∈ H, choose G* with the largest S(G*). For i, i+1 both in A or both in B, the transposition τ = (i i+1) lies in H, so G*^τ is one of the graphs we chose from and S(G*) ≥ S(G*^τ); by Lemma 3, row i of G* is at least row i+1. So G* satisfies P7, and P8 holds with j the number of edges of G*[B], which lies in [0, C(n−1−D, 2)]. ∎

So, to prove that no good graph with at least E edges exists, it is enough that no graph satisfies the predicate of any listed case.

## The encoding of one case

Variables: x(u,v) for each pair u < v (edge), t(a,b,c) for each triple a < b < c (triangle), and auxiliary variables of the counters and of the lexicographic constraints.

**Totalizer.** For a list of literals L and a cap κ ≥ 1, `totalizer(L, κ)` returns output variables r_1, …, r_s with s = min(|L|, κ). A leaf (a single literal) is its own output. An inner node splits L into a left and a right half, builds their totalizers with the same cap (outputs a_1..a_p and b_1..b_q, so p = min(|left|, κ) and q = min(|right|, κ)), and adds outputs r_1..r_s, s = min(p+q, κ) = min(|L|, κ), with the clauses

- (up) ¬a_i ∨ ¬b_j ∨ r_{i+j} for 0 ≤ i ≤ p, 0 ≤ j ≤ q, 1 ≤ i+j ≤ s (a literal with index 0 is left out);
- (down) ¬r_{i+j+1} ∨ a_{i+1} ∨ b_{j+1} for 0 ≤ i ≤ p, 0 ≤ j ≤ q, i+j+1 ≤ s (a_{p+1} is left out when i = p, and b_{q+1} when j = q).

When i = p in a (down) clause, p + 1 ≤ i + j + 1 ≤ s ≤ κ, so p < κ and therefore p = |left|: "at least p+1 of the left half" is impossible, and leaving the literal out is correct. The same holds for j = q.

**Lemma T (totalizer exactness).** In every assignment satisfying these clauses, r_t is true if and only if at least t literals of L are true, for every t ≤ s. Conversely, every assignment of L extends to one satisfying the clauses, by giving each output that value.

*Proof.* Induction on the tree; a leaf is clear. Let c_a and c_b be the numbers of true literals in the two halves, c = c_a + c_b, and assume the statement for the two children. Note c_a ≤ |left| and c_b ≤ |right|.
If c ≥ t: let i = min(c_a, t) and j = t − i. Then j ≤ c_b (if i = c_a, then j = t − c_a ≤ c_b; otherwise j = 0). Also i ≤ p, because i ≤ c_a ≤ |left| and i ≤ t ≤ κ; likewise j ≤ q. By induction a_i and b_j are true (or have index 0), so (up) makes r_t true.
If c < t: then c_a ≤ c < t ≤ κ, so c_a ≤ p, and likewise c_b ≤ q. The sums i + j with c_a ≤ i ≤ p and c_b ≤ j ≤ q take every value from c to p + q, and c ≤ t − 1 ≤ s − 1 ≤ p + q − 1, so we can choose such i, j with i + j + 1 = t. By induction a_{i+1} is false (i + 1 > c_a), or it is left out (i = p, see above); likewise b_{j+1}. So (down) makes r_t false.
Conversely, give every output the value [count ≥ index]: (up) holds because c_a ≥ i and c_b ≥ j give c ≥ i + j, and (down) holds because c_a ≤ i and c_b ≤ j give c ≤ i + j. ∎

So "at most m of L" is the unit ¬r_{m+1} (cap m+1), "at least m of L" is the unit r_m (cap m), and "exactly m" is both (cap m+1).

**Lexicographic constraint.** For rows a_1..a_L ≥ b_1..b_L: clause (a_1 ∨ ¬b_1); for p = 1..L−1 a variable e_p with e_p ↔ (e_{p−1} ∧ (a_p ↔ b_p)) (with e_0 = true; written as the clauses e_p → e_{p−1}, e_p → (a_p ∨ ¬b_p), e_p → (¬a_p ∨ b_p), e_{p−1} ∧ a_p ∧ b_p → e_p, e_{p−1} ∧ ¬a_p ∧ ¬b_p → e_p); and for p = 2..L the clause ¬e_{p−1} ∨ a_p ∨ ¬b_p. In every satisfying assignment e_p is true exactly when the first p entries of the rows agree (induction on p), so the clauses say: at the first position where the rows differ, a has 1 and b has 0. That is a ≥ b lexicographically, and every pair of rows with a ≥ b satisfies the clauses with e_p set to "the first p entries agree".

**Clause families** of the CNF for case (n, k, E, D, m [, j]) (`encode.py`, function `build`):

- (T) for each triple: t(a,b,c) → x(a,b), t → x(a,c), t → x(b,c), and x(a,b) ∧ x(a,c) ∧ x(b,c) → t. So t(a,b,c) is true exactly when abc is a triangle.
- (B1) for each pair uv: ¬x(u,v) ∨ ⋁_{w} t(u,v,w).
- (B2) for each pair uv, if k < n−2: at most k of {t(u,v,w) : w ≠ u, v}.
- (Z) units x(0,w) for 1 ≤ w ≤ D and ¬x(0,w) for w > D.
- (G) for each vertex v: a totalizer over {x(v,w) : w ≠ v} with cap min(D+1, n−1), and, if D < n−1, the unit "not at least D+1".
- (I1) for each pair uv and each d: ¬x(u,v) ∨ ¬[deg(u) ≥ d] ∨ ¬[deg(v) ≥ n+k+1−d], whenever both outputs exist.
- (I2) for each a ∈ A: ¬[deg(a) ≥ n+k−D+1], when that output exists.
- (C) at least E − D of the x(u,v) with u ≥ 1 (if E − D ≥ 1; the empty clause if E − D exceeds their number).
- (M, cases (D, m) only) exactly m of {x(a,b) : a < b in A}.
- (Tt, cases (D, m) only) for each v ≠ 0: a totalizer over {t(v,a,b) : a < b, a, b ≠ v} with cap m+1, and the clause ¬[deg(v) ≥ D] ∨ ¬[t(v) ≥ m+1] when the second output exists.
- (L) for each i with i, i+1 both in A or both in B: row i ≥ row i+1 over the columns V \ {i, i+1}.
- (J, optional) exactly j of {x(a,b) : a < b in B}.

Here [deg(v) ≥ d] and [t(v) ≥ s] are the totalizer outputs of (G) and (Tt).

**Theorem 2 (the CNF is exactly the case).** (a) If an assignment satisfies the CNF of a case, the graph G with edge set {uv : x(u,v) true} satisfies the predicate of that case. (b) If a graph G satisfies the predicate of a case, then setting x(u,v) = [uv ∈ G], t to the triangles of G, every counter output to its exact value and every e_p to "prefixes agree" satisfies the CNF.

*Proof.* (a) By (T), t(u,v,w) is true iff uvw is a triangle, so Σ_w t(u,v,w) = b(uv) if uv is an edge and 0 otherwise. By Lemma T every counter output has its exact value. (B1) gives b(uv) ≥ 1 for every edge and (B2) gives b(uv) ≤ k: P1. (Z) gives P3. (G) gives P4. (C) gives at least E − D edges not at 0, plus the D edges at 0: P2. (M) gives P5. (Tt): a vertex v ≠ 0 with deg(v) = D has t(v) = Σ t(v,a,b) ≤ m: P6. (L) gives P7 by the lemma on the lexicographic constraint. (J) gives P8. (I1) and (I2) only remove assignments.
(b) (T), the counters and the e_p hold by the choice of values (Lemma T and the lexicographic lemma). (B1), (B2) by P1; (Z) by P3; (G) by P4; (C) by P2 and P3; (M) by P5; (Tt) by P6; (L) by P7; (J) by P8. (I1): if uv is an edge with deg(u) ≥ d and deg(v) ≥ n+k+1−d, then deg(u) + deg(v) ≥ n+k+1, against Fact 2 (G is good by P1). (I2): every a ∈ A is adjacent to 0, deg(0) = D by P3, so Fact 2 gives deg(a) ≤ n+k−D. ∎

**Corollary.** If drat-trim verifies an UNSAT proof for the CNF of every listed case, then no graph on n vertices with at least E edges has all book sizes in [1, k], so M_k(n) ≤ E − 1.

*Proof.* drat-trim's verdict means the CNF is unsatisfiable (soundness of DRAT). If a good graph with at least E edges existed, Theorem 1 gives a listed case and a relabelling satisfying its predicate, and Theorem 2(b) a satisfying assignment of that case's CNF. ∎

What a reader has to trust: that `encode.py` writes the clause families above (it is short, and the controls test it against exhaustive search and with planted graphs), CaDiCaL only for producing the proof, and drat-trim for checking it. The CNF that drat-trim checked can be regenerated with the command stored in each case record (`encoder` field) and compared with the stored SHA-256.

### Optional split

With `SPLIT_OUTER_UP_TO_D=d`, each case (D) or (D, m) with D ≤ d is replaced by the cases j = 0, …, C(n−1−D, 2) with (J) added. The number of edges inside B is some j in that range, so the subcases cover the case (Theorem 1 already includes P8). The split leaves the total work about the same (measured on n = 16, D = 9, m = 11: 370 s unsplit, about 390 s summed over the 16 subcases) and shortens the longest case, which helps when one case dominates the wall time. Tested end to end on n = 13, k = 3 with `SPLIT_OUTER_UP_TO_D=9`: at E = 46 all 67 cases UNSAT with verified proofs, and at E = 45 a SAT subcase (D = 7, m = 10, j = 7) gives a VALID witness. It is not used by the default n = 16 run.

## Witnesses

`check_graph.py` reads a file `n <N>` followed by one edge `u v` per line, rejects loops, repeated edges and vertices out of range, computes every book size by listing common neighbours, and prints VALID only if every book size lies in [1, k] (and, if a third argument is given, the graph has at least that many edges). It does not import anything from the encoder.

A witness comes either from a SAT case (the model is decoded by `solve_case.py` through the variable map written next to the CNF, then checked) or from `lsearch` (then checked, and planted into its case CNF with `plant.py`).

`plant.py` takes a graph, finds its case as in the proof of Theorem 1 (vertex of maximum degree with the most triangles, its neighbours, the rest), and computes a labelling that meets (P7) by adjacent swaps: while some i, i+1 in the same block have row i < row i+1, swap them. Each swap strictly increases S (Lemma 3), so this stops, and when it stops (P7) holds. The graph is then written into the case CNF as unit clauses and given to CaDiCaL: a good graph must give SAT. With `--perturb add|remove` it toggles one pair chosen so that the case structure (P3 to P7) still holds and some book leaves [1, k]; that must give UNSAT.

Witnesses in `witness/`:

- `n16_k3_E64.txt` (local search) and `n16_k3_E64_sat.txt` (SAT, case D = 9, m = 13 at E = 64, found in 86 s): 64 edges, every book size in {2, 3}, VALID. The local-search one has degrees 9, 9, 9, 8 (×11), 7, 6, and its three vertices of degree 9 lie in 13 triangles each; the SAT one has degrees 9, 8 (×14), 7, and its vertex of degree 9 lies in 13 triangles. Both fall in case D = 9, m = 13, consistent with that case being the slowest at E = 65.
- `n17_k3_E70.txt` (local search): 70 edges, books in {2, 3}, VALID; its case is again D = 9, m = 13. Local search did not find 71 edges in 4 runs of 100 to 600 s (not a proof of anything).

## Controls

`python3 controls.py --jobs 5 --extra-witness witness/n16_k3_E64.txt,3 witness/n17_k3_E70.txt,3` on 8 cores of a shared 28-core server, under `taskset -c 0-7 nice -n 10`, with the final code: **119 PASS, 0 FAIL** (log: `controls.log`).

1. Exhaustive search (`brute`): all 2^C(n,2) labelled graphs for n = 3, …, 8 (n = 8 takes 11 s) and all 274 668 and 12 005 168 graphs from `nauty-geng` for n = 9, 10 (these totals are the known numbers of graphs). M_1(3..10) = 3, 3, 6, 6, 9, 12, 18, 18 as published: 8 PASS.
2. The SAT pipeline (`run.sh`, the same code as for n = 16) against the exhaustive values, for every n = 3, …, 10 and every k = 1, …, n−2: at E = M + 1 every case UNSAT with a verified proof (or every case removed by L1 to L3), and at E = M a SAT case whose decoded witness the checker accepts: 36 PASS.
3. Published values, each by a full run at E = M + 1 (PROVED) and a witness with M edges (from the SAT pipeline for k = 1 and from local search for k = 2, 3; checked and planted): M_1(11..14) = 21, 27, 30, 36; M_2(13..15) = 39, 44, 51; M_3(13..15) = 45, 52, 60: 20 PASS. M_2(16) = 57 was not attempted.
4. Checker: for 12 witnesses (the 10 above and the n = 16 and n = 17 ones), all C(n, 2) one-pair toggles; the checker's verdict agrees with an independent recomputation in `controls.py` on every toggle, and every toggle that pushes a book out of [1, k] is rejected (between 33 and 91 per witness). A loop, a repeated edge, a vertex out of range and a claimed count one above the true count are rejected: 16 PASS.
5. Planted graphs: each witness, put into its case CNF as units, is SAT; at E one above its edge count it is UNSAT; with one pair toggled so that P3 to P7 still hold but a book leaves [1, k] it is UNSAT (where such a toggle exists; the 15 NOTE lines list where none does): 33 PASS.
6. Damaged proofs (case n = 13, k = 3, E = 46, D = 8, m = 10, 332 427 proof lines): the intact text proof is verified; with the second half removed, the last tenth removed, every third added clause removed, or one literal negated in 50 added clauses, drat-trim says NOT VERIFIED; a binary proof cut in half is NOT VERIFIED: 6 PASS. (Removing only the final empty clause is not a damage: drat-trim still finds the conflict by unit propagation and verifies, which is correct.)

## Measurements for n = 16, k = 3, E = 65

CaDiCaL 1.9.5 and drat-trim, on 8 cores of a shared 28-core server with other jobs running, under `nice -n 10`. Every row: `measurements/n16_k3_E65_timings.tsv`; records written by `solve_case.py`: `measurements/sample_n16_k3_E65/*.json`.

`cases.py 16 3 65` keeps D = 9, 10, 11, 12 (L1 removes D ≤ 8, L2 removes D ≥ 13; for D = 13 the bound is 13 + 13·6 + 2·13 = 117 < 130) and, with the default threshold, splits D = 9 into m = 5, …, 13: 12 cases.

| case | CaDiCaL (s) | proof | drat-trim (s) |
|---|---:|---:|---:|
| D=9, m=5 | 1.4 | 1.2 MB | |
| D=9, m=6 | 2.3 | 4.2 MB | |
| D=9, m=7 | 9.0 | 11 MB | |
| D=9, m=8 | 19.5 | 20 MB | |
| D=9, m=9 | 55.7 (77.9 in `solve_case.py`) | 44 MB | 93.4, VERIFIED |
| D=9, m=10 | 137 | 88 MB | 241, VERIFIED |
| D=9, m=11 | 370 | 200 MB | 722, VERIFIED |
| D=9, m=12 | 593 | 318 MB | 1241, VERIFIED |
| D=9, m=13 | 582 | 308 MB | 1167, VERIFIED |
| D=10 | 37.5 | 42 MB | |
| D=11 | 1.9 | 3.4 MB | |
| D=12 | 0.4 | 0.7 MB | |

All 12 cases were solved (UNSAT) in these timing runs, but only D = 9 with m = 9 to 13 had its proof checked; the others were timing runs whose proofs were deleted. So this is **not** a proof of M_3(16) ≤ 64: that needs the full run of `run.sh`, which checks every proof. That run was made afterwards; its records are in `../logs/first_n16/`.

Other measurements: D = 9 unsplit did not finish in 1200 s (588 MB of proof by then), which is why D = 9 is split by m. Splitting D ≥ 10 by m costs more than it saves (D = 10: m = 10, 13, 15 alone take 9.9 + 63 + 33 s against 37.5 s unsplit). Splitting D = 9, m = 11 further by j gives 390 s summed and 126 s for the largest subcase, against 370 s unsplit. At E = 64 the case D = 9, m = 13 is SAT in 86 s and its witness is VALID.

### Estimate of the full run, n = 16, k = 3, E = 65, 8 cores

- CaDiCaL: about 1 810 s summed (1 770 s for D = 9, 40 s for D = 10 to 12).
- drat-trim: 1.2 to 2.1 times the solving time of the same case (larger for the larger proofs), about 3 600 s summed.
- Total about 5 400 CPU seconds (1.5 CPU hours). The run starts with the hardest cases (`order.txt`: D ascending, m descending), so m = 13, 12, 11, 10 start together; the longest is m = 12, about 600 s + 1 240 s ≈ 31 min. **Wall time on 8 cores: about 35 to 45 minutes**, bounded by that case; with `SPLIT_OUTER_UP_TO_D=9` the longest case drops to a few minutes and the wall time to about 5 400 / 5.5 ≈ 17 to 25 minutes, at the price of 9 × 16 = 144 cases for D = 9 instead of 9 (measured only for m = 11).
- Disk: at most about 1 GB of proofs at the same time (the four largest), deleted after checking; drat-trim needed up to 550 MB of memory per case.

## n = 17 (measured only in part)

This section was written before program 2 found a graph with 71 edges (`../data/witness_n17_e71.txt`). Because of that witness the full n = 17 run is at E = 72, not 71: `cases.py 17 3 72 --split-outer-up-to 11` gives 226 cases (D = 9 with m = 5, …, 13, D = 10 and D = 11, each split by j, and D = 12) and excludes 40 values by the lemmas; the lists are `../data/first/cases_n17.txt` and `../data/first/excluded_n17.txt`, and the outcome is in `../README.md`.

Local search finds 70 edges for n = 17, k = 3 within seconds (`witness/n17_k3_E70.txt`, VALID, case D = 9, m = 13) and did not find 71 in 4 runs of 100 to 600 s. So the n = 17 run would be at E = 71: `cases.py 17 3 71` keeps D = 9, …, 13 (L1 removes D ≤ 8; L2 removes D = 14: 14 + 14·6 + 2·14 = 126 < 142) and gives 13 cases (D = 9 split into m = 5, …, 13).

CaDiCaL times at n = 17, E = 71 (proof written to /dev/null, so no drat-trim time), against the same case at n = 16, E = 65:

| case | n = 17 (s) | n = 16 (s) | ratio |
|---|---:|---:|---:|
| D=9, m=7 | 558 | 9.0 | 62 |
| D=9, m=8 | > 1 800 | 19.5 | > 92 |
| D=9, m=9 | > 1 800 | 56 | > 32 |
| D=9, m=10 | > 1 800 | 137 | > 13 |
| D=9, m=13, j=12 (one of 22 subcases) | > 1 500 | | |
| D=9, m=13, j=15 (one of 22 subcases) | > 1 500 | | |
| D=10 | > 1 800 | 37.5 | > 48 |
| D=10, m=10 | 300 | 9.9 | 30 |
| D=11 | 475 | 1.9 | 250 |
| D=12 | 10.4 | 0.4 | 29 |
| D=13 | 18.9 | (excluded by L2) | |

**Estimate for n = 17, k = 3, E = 71.** Where a comparison is possible the cases grow by a factor of 30 to 250 from n = 16 to n = 17, and the D = 9 cases by at least 60 to 90; two single subcases (j = 12 and j = 15 of 22) of the hardest case D = 9, m = 13 each take more than 1 500 s, while the whole of that case took 582 s at n = 16. Taking a factor of 100 on the 1 810 s of n = 16 and drat-trim at twice the solving time gives about 1 810 × 100 × 3 ≈ 540 000 CPU seconds, **about 150 CPU hours, with a plausible range of 75 to 500**. That is about 27 hours of wall time on 8 cores of a shared server (about 5.5 effective), or about 8 hours (4 to 25) on about 20 cores. The cases D = 9, m ≥ 9 and D = 10, 11 would have to be split by j (`SPLIT_OUTER_UP_TO_D=11`) so that no single case runs for many hours, and perhaps further. Disk is the other limit: the n = 16 proofs grew at about 0.5 MB per second of solving, so a case of one hour writes about 2 GB, and with 13 GB free only about 4 such cases can run at once (`JOBS=4`); `MIN_FREE_GB` only stops new cases from starting. Before committing to it, a pilot of the subcases of D = 9, m = 13 would pin the estimate down.
