# Referee report: the claim M_3(17) = 71 (Erdős problems 80 / 600)

Referee: an AI (Claude, Anthropic), acting as an independent referee, working from scratch.
No human has reviewed this report or the code.

**Verdict: no refutation found.** The witness is valid, and my own exhaustive computation (written from
scratch, case split proved complete, 16 739 UNSAT CNFs checked by drat-trim, 34 120 cases removed by a
counting lemma) finds no graph on 17 vertices with ≥ 72 edges and every edge in 1..3 triangles. So I
reproduce M_3(17) = 71. The one part not certified by a proof checker is the counting lemma used to
exclude cases (§3.1 F3, §7), which I checked by hand and tested heavily.

## 1. What I read

- `review17/claims.md` and `review17/claims/n17_71edges.txt` (the only files read under `problems/`).
- For the definition: the Formal Conjectures Lean files `FormalConjectures/ErdosProblems/600.lean`
  and `80.lean` (raw.githubusercontent.com/google-deepmind/formal-conjectures, `main`). In 600.lean,
  `Erdos600Prop n e r` says every graph on `Fin n` with at least `e` edges, every edge in a triangle,
  has an edge in at least `r` triangles, and `eFunction n r` is the least such `e`. Hence
  e(n, r) − 1 is the largest edge count of a graph on n vertices in which every edge lies in
  between 1 and r − 1 triangles, i.e. e(n, r) = M_{r−1}(n) + 1, as claims.md says.
- Nothing else: no author code, no results folder, no erdosproblems.com.

All code below was written by me from scratch for this review. Tools used as black boxes:
nauty `geng`/`labelg` (graph enumeration), CaDiCaL 1.7.3 (SAT solver), drat-trim (DRAT checker,
built from github.com/marijnheule/drat-trim).

## 2. The witness (lower bound)

Parsed `n17_71edges.txt` and recomputed everything from the edge list with two separate programs
(`src/check_witness.py`, Python, and `src/checkgraph.c`, C):

- header `17 71`; 71 edge lines; 71 distinct edges; no loop; no repeated edge; all endpoints in 0..16;
- degree sequence 10, 10, 9, 9, 8 (×13);
- every edge lies in 1, 2 or 3 triangles: 3 edges in 1 triangle, 18 in 2, 50 in 3 (63 triangles,
  Σ t(e) = 189 = 3·63);
- result: **OK** from both programs.

Controls that must fail on the same file: `checkgraph witness 3 72` (asks for ≥ 72 edges) → FAIL;
`checkgraph witness 2 71` (asks for every edge in ≤ 2 triangles) → FAIL. Both failed as they should.

So M_3(17) ≥ 71 is confirmed.

## 3. Method for the upper bound

Notation: G is a simple graph on n vertices in which every edge lies in t(e) ∈ [1, k] triangles,
with at least m edges. Δ = max degree. For a vertex v of degree d: N = N(v), H = G[N],
R = V ∖ N[v], r = |R| = n − 1 − d. For w ∈ R: A_w = N(w) ∩ N, a_w = |A_w|.

### 3.1 Facts used (each with proof)

**F1 (link).** For u ∈ N, the number of triangles on uv equals |N(u) ∩ N| = deg_H(u). So H has all
degrees in [1, k].

**F2 (degree range).** ⌈2m/n⌉ ≤ Δ, and with d = Δ: m ≤ d + ⌊kd/2⌋ + d·r.
Proof: m = d + e(H) + x + y with x = e(N, R), y = e(R). e(H) ≤ ⌊kd/2⌋ by F1.
Σ_{w∈R} deg w = x + 2y ≤ r·d, and x ≤ d·r, so 2(x + y) ≤ 2dr.
For n = 17, k = 3, m = 72 this leaves d ∈ {9, 10, 11, 12}.

**F3 (counting bound for a case (d, H) and a profile).** Let v have maximum degree d.
(i) For an edge uu′ of H the triangles on uu′ are v, the common H-neighbours, and the w ∈ R with
u, u′ ∈ A_w (disjoint sets), so #{w : u, u′ ∈ A_w} ≤ k − 1 − |N_H(u) ∩ N_H(u′)|. Summing over E(H):
Σ_w e(H[A_w]) ≤ (k − 1)e(H) − 3t(H) =: B_H, where t(H) = triangles of H.
(ii) e(H[A_w]) ≥ f_H(a_w) := min{e(H[S]) : |S| = a_w} (computed by enumerating all subsets of V(H)).
(iii) Each u ∈ N has at most min(r, d − 1 − deg_H(u)) neighbours in R, so Σ_w a_w ≤ X_H := Σ_u min(r, d − 1 − deg_H(u)).
(iv) For w ∈ R: deg_R(w) ≤ min(r − 1, d − a_w) (as deg w ≤ d). If ww′ is an edge inside R then
|A_w ∩ A_w′| ≤ t(ww′) ≤ k and |A_w ∩ A_w′| ≥ a_w + a_w′ − d, so a_w + a_w′ ≤ d + k.
Hence y = e(R) ≤ Y(a) := the maximum number of edges of a graph on R with degree caps
min(r − 1, d − a_w) using only pairs with a_w + a_w′ ≤ d + k (computed exactly by exhaustive search).
(v) m = d + e(H) + Σ_w a_w + y.
So the sorted vector a = (a_w) ("profile") of any such G satisfies Σ f_H(a_w) ≤ B_H, Σ a_w ≤ X_H and
d + e(H) + Σ a_w + Y(a) ≥ m. A profile meeting these three conditions is called feasible; a case
(d, H) with no feasible profile is empty ("EXCLUDED"). Earlier parts of the run used two weaker
upper bounds for y in place of Y(a): ⌊Σ_w min(r−1, d−a_w)/2⌋, and the same with each cap also limited
by the number of allowed partners. Both are ≥ Y(a), so they give larger feasible sets and every
exclusion they make is also valid.

### 3.2 The case split and why it is complete

Suppose G on n vertices has ≥ m edges and every edge in 1..k triangles. Let d = Δ(G) and v a vertex
of degree d. By F2, d is in the computed range. By F1, G[N(v)] is isomorphic to exactly one graph H
in the list `geng -d1 -Dk d` (all graphs on d vertices with min degree ≥ 1, max degree ≤ k, one per
isomorphism class). Relabel G: v → 0, N(v) → 1..d through an isomorphism onto H (H's vertex i
becomes i + 1), R → d+1..n−1 sorted by a key that does not depend on how R is labelled. The relabelled
graph satisfies every clause of the CNF for case (d, H):

- the triangle constraints, the edge count ≥ m (isomorphism invariant);
- deg(x) ≤ d for all x (d is the maximum degree);
- x(0, j) true exactly for j ≤ d, and the edges inside 1..d equal to H;
- symmetry breaking on R only: in **baseline** mode the rows a(w) = (x(1,w), …, x(d,w)) are in
  non-increasing lexicographic order; in **profile** mode R is sorted by (a_w, a(w)) non-increasing
  and the CNF for profile a fixes |A_w| = a_w exactly and requires lex order between consecutive rows
  with equal a_w. Sorting by a labelling-invariant key is always possible, so these constraints only
  remove relabellings.

In profile mode the CNFs are one per feasible profile; by F3 the profile of G is feasible. Hence: if
every CNF of every non-excluded case is UNSAT, no such G exists. For each case exactly one closing
record is counted (EXCLUDED, or UNSAT with every CNF verified, in one mode); the argument above holds
case by case, so mixing modes between cases (and mixing the two equivalent at-most-k encodings below)
is sound. No extra rule for choosing v (beyond "a vertex of maximum degree") and no automorphism
breaking on H was used in any run that counts; I tried such rules only in timing tests.

### 3.3 Encoding

Variables x(i,j) for edges; c(i,j,w) ↔ x(i,w) ∧ x(j,w). For every pair: x(i,j) → ∨_w c(i,j,w) (≥ 1
triangle) and x(i,j) → at most k of the c(i,j,·) (either all (k+1)-subsets as clauses, "direct", or a
Sinz sequential counter guarded by x(i,j), "counter"). Edge count ≥ m and degrees ≤ d by Sinz
sequential counters. Lexicographic order by the standard prefix-equality chain.

### 3.4 Checking

Every UNSAT answer was certified: CaDiCaL wrote a DRAT proof, drat-trim checked it against the same
CNF file (backward mode), and only the verdict line `s VERIFIED` was accepted; the proof was then
deleted. Every SAT answer was decoded into an edge list and checked by an independent C program
(`checkgraph.c`) that recomputes triangle counts from scratch.

## 4. Validation of the method (controls)

### 4.1 Brute force, small n

`geng` enumerated every graph on n ≤ 10 vertices (12 005 168 graphs for n = 10) and `src/brute.c`
recorded the largest edge count with every edge in 1..k triangles (`logs/brute_small.log`):

| n | 5 | 6 | 7 | 8 | 9 | 10 |
|---|---|---|---|---|---|---|
| M_2(n) | 8 | 12 | 15 | 18 | 21 | 26 |
| M_3(n) | 10 | 12 | 16 | 21 | 27 | 31 |

For every n = 5..10 and k = 2, 3 I ran (`logs/validate_small.log`, `logs/validate_small2.log`):
the plain SAT encoding without any split (SAT at m = M, UNSAT at m = M + 1); the split in baseline
mode without the counting bound; and the split with the counting bound and profiles. All agree with
brute force: at m = M a satisfying case was found and its graph passed `checkgraph`; at m = M + 1
every case was UNSAT with a verified DRAT proof, excluded, or outside the degree range of F2.
(For n = 5, k = 3, m = 11 > C(5,2) the plain run crashed on an encoder edge case I fixed later; the
split runs covered it.)

### 4.2 Completeness of the neighbourhood lists

For d = 2..12 and k = 2, 3, `src/orbitcheck.c` (my own code: automorphism counting by backtracking,
and a dynamic programme over degree vectors) checked Σ_H d!/|Aut H| over the geng list against the
number of labelled graphs on d vertices with all degrees in [1, k]: all 22 lines MATCH
(e.g. d = 12, k = 3: 25 381 classes, 6 532 014 077 809 labelled graphs both ways), and `labelg`
found no duplicate (`logs/geng_completeness.log`). So each list holds every isomorphism class once.
My Python graph6 parser was checked on the d = 9 list: all 741 graphs have degrees in [1, 3] and the
edge-count histogram equals geng's own counts.

### 4.3 Validation of the counting bound F3

F3 does most of the work in the final run, so I tested it on real graphs: for every graph G
satisfying the triangle condition, for every maximum-degree vertex v, (a) m(G) ≤ both bounds and
(b) G's own profile is in the feasible list computed for target m = m(G) (`src/lemma_check.py`).
Graphs tested: all such graphs on n = 6, 7, 8, 9 (k = 2 and 3; 14 867 graphs for n = 9, k = 3), all on
n = 10 for k = 2 (12 381), and all on n = 10 for k = 3 with ≥ 27 edges (3 488). Violations: **0**
(`logs/lemma_check.log`). The same check passes for every graph found by SAT or annealing in the
controls below, including the claimed witness and a 71-edge graph on 17 vertices
(`logs/sat_graphs_lemma_check.log`).

Independently of F3, the plain baseline encoding (no bound) proved UNSAT, with verified DRAT,
for cases that F3 excludes: 53 of the first 99 d = 9 cases (an early run without the bound), the 23
d = 12 cases that survive the weakest form of F3, and 62 randomly drawn excluded cases (12 with d = 9,
20 with d = 10, 30 with d = 11) (`logs/xcheck_*`, `logs/main_n17_k3_m72.jsonl`).

### 4.4 Published control values, n = 13..16

Run with exactly the final pipeline (bound + profiles/baseline hybrid). "UNSAT" counts cases closed
by verified DRAT proofs; "excl." counts cases with no feasible profile.

| control | upper side (≥ M + 1 edges) | lower side (≥ M edges) |
|---|---|---|
| M_3(13) = 45 | 1 015 cases: 991 excl., 24 UNSAT ✔ (also an earlier run with no bound: 1 015 UNSAT ✔) | SAT, graph checked ✔ |
| M_3(14) = 52 | 3 397 cases: 3 372 excl., 25 UNSAT ✔ | SAT, graph checked ✔ |
| M_3(15) = 60 | 3 123 cases: all excluded ✔ | SAT, graph checked ✔ |
| M_3(16) = 64 | 35 903 cases: 35 365 excl., 538 UNSAT ✔ | SAT, graph checked ✔ |
| M_2(13) = 39 | 87 cases: 68 excl., 19 UNSAT ✔ | SAT, graph checked ✔ |
| M_2(14) = 44 | 87 cases: 61 excl., 26 UNSAT ✔ | SAT, graph checked ✔ |
| M_2(15) = 51 | 137 cases: 104 excl., 33 UNSAT ✔ | SAT, graph checked ✔ |
| M_2(16) = 57 | 203 cases: 149 excl., 54 UNSAT ✔ | SAT, graph checked ✔ (annealing found a 57-edge graph with Δ = 8; its case, d = 8, index 12, at m ≥ 57 is SAT with the final encoder in 0.03 s; a full first-SAT sweep with one worker was too slow and was stopped) |

All eight published values are reproduced.

### 4.5 Control that must fail at n = 17

Asking for ≥ 71 edges on 17 vertices must be satisfiable. I located the witness's neighbourhood
graph (a cubic graph on 10 vertices) in the d = 10 list (index 2373, via `labelg`) and ran that case
at m ≥ 71 with the same encoder: **SAT** in 59 s, the model has 71 edges and passes `checkgraph`
(`logs/mustsat_witnesscase.out`, `logs/mustsat_n17_m71.graph`). The same case at m ≥ 72 is UNSAT
(verified) in the main run.

## 5. Main result: no graph on 17 vertices with ≥ 72 edges and every edge in 1..3 triangles

F2 gives Δ ∈ {9, 10, 11, 12}. All 35 903 cases (d, H) were closed (`logs/final_tally_n17.log`):

| Δ = d | cases | excluded by F3 | UNSAT cases | DRAT-verified CNFs | solve CPU | check CPU |
|---|---|---|---|---|---|---|
| 9 | 741 | 322 | 419 (403 profile mode, 16 baseline) | 12 766 | 8 787 s | 13 634 s |
| 10 | 2 382 | 1 133 | 1 249 (716 profile mode) | 3 858 | 4 162 s | 4 996 s |
| 11 | 7 399 | 7 284 | 115 | 115 | 79 s | 73 s |
| 12 | 25 381 | 25 381 | 0 | 0 | 0 | 0 |
| total | 35 903 | 34 120 | 1 783 | 16 739 | 13 028 s | 18 704 s |

No case was SAT, no proof failed to verify, no case is missing. CPU times are for the final records only;
aborted and exploratory runs (an early baseline run, encoding comparisons) used several more CPU-hours.
Wall time on the compute machine: the final main runs went from 15:51 to 18:10 local time (3–6 workers,
shared with the controls; the machine was heavily loaded by other jobs). The whole review, including
validation and the heuristic search, took about 3 h 45 min of wall time (15:03 to 18:45).

## 6. Heuristic search for a counterexample

`src/anneal.c`: simulated annealing over graphs on n vertices with exactly m edges; a move swaps an edge
with a non-edge; penalty = 2·#(edges in no triangle) + Σ_e max(0, t(e) − k); random restarts.

- Calibration (must succeed): 45 edges on 13 vertices (1 s), 64 on 16 (< 1 s), 71 on 17 (33 s),
  57 on 16 with k = 2 (< 1 s). All outputs pass `checkgraph`.
- Must not succeed: 65 edges on 16 vertices, 300 s: not found (best penalty 1).
- Target, 72 edges on 17 vertices, k = 3: 7 runs, 2 × 1200 s and 5 × 1800 s (11 400 s in total, about 2.9 × 10^10 moves, about 10 500
restarts): **no valid graph found**; the best penalty reached was 3 in every run (`logs/anneal.log`).
The same program finds 71-edge graphs in about half a minute, so this is real (though only heuristic)
evidence that 72 is out of reach.

## 7. Things I could not do or that need care

- The exclusion of 34 120 cases rests on my counting lemma F3 (proof in §3.1) and its code
  (`src/bound.py`). It was validated empirically (§4.3: 0 violations on more than 30 000 real graphs,
  and 138 excluded cases re-proved UNSAT by the bound-free encoding), but it was not machine-checked.
  A fully bound-free run of d = 9 was too slow for the budget: the hardest bound-free cases took 3–10
  minutes each.
- Each UNSAT CNF is certified by drat-trim, but the CNFs themselves come from my encoder; its
  correctness is supported by the brute-force agreement for n ≤ 10 and the n = 13..16 controls, not
  by a formal proof.
- An attempt to use LRAT (cadical `--lrat`, `lrat-check`) gave no verdict and was abandoned; all counted
  proofs are DRAT checked by drat-trim.
- geng was trusted for the neighbourhood lists, but checked by orbit counting (§4.2).

## 8. Files

- Code: `review17/referee/src/` (encoder `encode.py`, driver `split.py`, bound `bound.py`, checkers
  `checkgraph.c`, `check_witness.py`, `brute.c`, `orbitcheck.c`, `lemma_check.py`,
  `graph_profile_check.py`, annealer `anneal.c`, run scripts).
- Logs: `review17/referee/logs/` (one `.jsonl` line per case with status, times, DRAT verdict;
  `.plan` files with the case lists; SAT graphs; no proofs). The counted runs are the tags
  `p9_…`, `p10_…`, `p11_…`, `p12_…` (n = 17), `c2_…`/`c2sat_…` and `mustsat_…` (controls),
  `xcheck_…` (cross-checks), `small*`/`validate_small*` (n ≤ 10). Files named `test_*`, `t4*`, `t10*`,
  `probe_*`, `whole_*` and `main_n17_k3_m72.jsonl` (an early bound-free run on 99 cases, used only as a
  cross-check) are exploratory timing runs and are not counted; `small_n*_k1_*` come from a first run in
  which the k = 1 split crashed on a geng exit status and are not used (`ctrl_n13_k3_m46` is the bound-free
  n = 13 control quoted in §4.4).

## 9. Summary

- Witness: valid (17 vertices, 71 distinct edges, no loops or repeats, every edge in 1–3 triangles).
- Controls: brute force n ≤ 10 (k = 2, 3) reproduced by three SAT pipelines; all eight published values
  M_3(13..16) = 45, 52, 60, 64 and M_2(13..16) = 39, 44, 51, 57 reproduced (both sides); neighbourhood
  lists complete by orbit counting; the controls built to come out SAT or to fail did so (≥ 71 edges
  on 17 vertices is SAT with a checked model; the witness fails the checker at 72 edges and at k = 2;
  annealing finds 71 on 17 but not 65 on 16).
- Upper bound: 35 903 cases for Δ ∈ {9, …, 12}: 34 120 excluded by the counting lemma, 1 783 closed by
  16 739 DRAT-verified UNSAT CNFs; no SAT, no unverified proof, no missing case.
- Heuristic search: 7 annealing runs (3.2 CPU-hours) found no 72-edge graph.

VERDICT: NO REFUTATION FOUND

