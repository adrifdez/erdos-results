# Program 2 for M_k(n): SAT split by the full degree sequence

M_k(n) is the largest number of edges of a simple graph on n vertices (isolated
vertices allowed) in which every edge lies in at least 1 and at most k triangles.
For an edge uv, its *book size* b(uv) = |N(u) ∩ N(v)| is the number of triangles
containing uv. The target is M_3(16); the same code was later run at n = 17
(see `../README.md`).

This program was written only from `../SPEC.md`. It does not use or read program 1.

## Method in short

1. **Case split by the whole degree sequence.** `seqgen.py n k E` lists every
   non-increasing sequence d_0 ≥ … ≥ d_{n-1} that can be the degree sequence of a
   graph with **at least** E edges and all book sizes in [1, k]. It keeps a sequence
   only if it passes six necessary conditions (Lemmas 1–6 below). Each listed
   sequence is one case.
2. **One CNF per case.** `encode.py` writes a formula with one variable per vertex
   pair. Each vertex i gets degree exactly d_i, and every edge gets book size in
   [1, k]. The formula also has a lexicographic symmetry break that only compares
   vertices of equal degree (Lemma 8).
3. **Certified solving.** CaDiCaL 1.9.5 solves each CNF and writes a binary DRAT
   proof.
   - UNSAT: `drat-trim` must print `s VERIFIED`. The proof's SHA-256 and the
     verdict are kept, then the proof is deleted.
   - SAT: the model is decoded into an edge list. The independent `checker.py`
     must accept it, and its degree sequence must equal the case.
4. **Conclusion.** `summarize.py` reads the results of every case.
   - All cases UNSAT and verified: no graph on n vertices with at least E edges
     has all book sizes in [1, k], so M_k(n) ≤ E − 1.
   - Some cases SAT: let W be the most edges among them. Every case with more than
     W edges is UNSAT and verified, so M_k(n) = W.

**Why it is independent of program 1** ("SAT with a case split by maximum
degree"):

- **Split.** Every case fixes all n degrees. There is no special vertex and no
  case for a maximum degree.
- **Symmetry break.** It is the lex-leader inside classes of equal degree, proved
  from scratch below. There is no fixed neighbourhood of a maximum-degree vertex.
- **Cardinality encoding.** It is my own sequential unary counter, with every
  auxiliary variable fully defined (Tseitin equivalences). Book sizes are counted
  over triangle variables t_{uvw} = x_uv ∧ x_uw ∧ x_vw.
- **Pruning.** The only pruning is on degree sequences: sum of squares, degrees
  of adjacent vertices, Erdős–Gallai.
- **Code.** All of it was written here: encoder, sequence generator, checker and
  brute force. PySAT is not used; it is not installed.

## The claim this proves, and monotonicity

`run.sh n k E` proves the statement **"no graph on n vertices with at least E edges
has all book sizes in [1, k]"**. It does this by listing every sequence with degree
sum 2E' for each E' ≥ E (Lemma 7 bounds E'). No monotonicity in the number of
edges is assumed or used. Deleting edges does not preserve the property, and the
program does not rely on it.

Running at E = M (the value to confirm) proves both directions at once:

- the cases with exactly M edges give a witness;
- every case with M + 1 or more edges must be UNSAT.

## Notation

- G is a simple graph on vertex set V, with |V| = n.
- d(v) is the degree of v, and N(v) is its set of neighbours.
- e(G) = E' is the number of edges.
- An edge is *valid* if its book size is in [1, k]. A graph is *valid* if all its
  edges are valid.
- m is the number of non-isolated vertices.

## Part A. Exhaustiveness of the case split (`seqgen.py`)

Let G be a valid graph with E' ≥ E ≥ 1 edges, and let d be its degrees in
non-increasing order. Each lemma below states a condition that d must satisfy.

**Lemma 1 (no degree 1).** Every non-isolated vertex has degree ≥ 2. Also m ≥ 3.
*Proof.* Take an edge uv. Its book size is ≥ 1, so some w is adjacent to both u
and v. So u has the two neighbours v and w. Every non-isolated vertex lies on some
edge, so this applies to all of them. The triangle uvw has 3 non-isolated
vertices, so m ≥ 3. ∎

**Lemma 2 (largest degree).** d(v) ≤ m − 1.
*Proof.* Every neighbour of v is non-isolated and is not v itself. ∎

**Lemma 3 (adjacent degrees).** For every edge uv, d(u) + d(v) ≤ m + b(uv) ≤ m + k.
*Proof.*
- v ∈ N(u) and u ∈ N(v), so every vertex of N(u) ∪ N(v) is non-isolated. Hence
  |N(u) ∪ N(v)| ≤ m.
- By inclusion–exclusion, |N(u) ∪ N(v)| = d(u) + d(v) − |N(u) ∩ N(v)|
  = d(u) + d(v) − b(uv).
- So d(u) + d(v) ≤ m + b(uv), and b(uv) ≤ k because uv is valid. ∎

**Lemma 4 (sum of squares).** Σ_v d(v)² ≤ (m + k)·E'.
*Proof.*
- Σ_v d(v)² = Σ_{uv ∈ E(G)} (d(u) + d(v)). Vertex v contributes d(v) once for
  each of its d(v) edges.
- Bound each term by m + k with Lemma 3. ∎

**Lemma 5 (enough partners).** For each vertex v with d(v) ≥ 1, at least d(v) other
entries of the sequence lie in the interval [2, m + k − d(v)].
*Proof.* The d(v) neighbours of v are distinct vertices other than v.
- Each has degree ≥ 2 by Lemma 1.
- Each has degree ≤ m + k − d(v) by Lemma 3.

Their degrees are d(v) entries of the sequence other than the entry of v. ∎

**Lemma 6 (Erdős–Gallai, necessity only).** For every r, the sum of the r largest
degrees is at most r(r − 1) + Σ_{w outside} min(d(w), r).
*Proof.* Let S be r vertices of largest degree. Then
Σ_{v∈S} d(v) = 2·e(S) + e(S, V∖S).
- e(S) ≤ r(r − 1)/2.
- A vertex w outside S has at most min(d(w), r) neighbours in S. ∎

**Lemma 7 (finite range).** E' ≤ m(m + k)/4.
*Proof.* By Cauchy–Schwarz over the m non-isolated vertices,
(2E')² = (Σ d)² ≤ m·Σ d². Then Lemma 4 gives 4E'² ≤ m(m + k)E'. ∎

**What `seqgen.py` enumerates.** For each number of isolated vertices z with
m = n − z ≥ 3, and each E' with E ≤ E' ≤ ⌊m(m + k)/4⌋, it lists every
non-increasing sequence of m entries in [2, m − 1] with sum 2E'. These entries are
allowed by Lemmas 1 and 2. It appends z zeros to each.

The recursion prunes a branch only in two situations:

- **No completion exists.** The remaining sum cannot be split into the remaining
  slots with entries in [2, current maximum]. This is pure arithmetic.
- **The square bound fails.** The prefix sum of squares, plus the least possible
  sum of squares of any completion, exceeds the bound of Lemma 4. That least
  value is taken over all integer tuples with the remaining sum R and r slots,
  which is a superset of the actual completions. It equals
  extra·(q + 1)² + (r − extra)·q², where q = ⌊R/r⌋ and extra = R mod r.
  Why: if two entries differ by 2 or more, moving 1 from the larger to the smaller
  lowers the sum of squares strictly. So the minimum is the balanced tuple. Every
  completion has at least this sum of squares, so a pruned branch holds no
  sequence that satisfies Lemma 4.

The sequences that survive are then filtered by Lemma 5 and Lemma 6. So every
valid graph with at least E edges has its sorted degree sequence in the list.
**The split is exhaustive.**

`seqcheck.py` is a separate naive enumerator. It lists all non-increasing
sequences over {0, 2, …, n−1} with even sum ≥ 2E, with no square pruning, and
applies Lemmas 1–6 written out again. The controls compare the two lists. They
agree for (16, 3, 65): 5087 sequences, and for the smaller triples in the controls.

## Part B. The formula for one case (`encode.py`)

Fix a case: n, k, and a non-increasing sequence d. Let m be its number of nonzero
entries. There is one primary variable x_uv for each pair u < v. Define the
constraint set C(d) on labelled graphs with vertex set {0, …, n−1}:

- (a) d(i) = d_i for every i;
- (b) every edge uv has b(uv) ≥ 1;
- (c) every edge uv has b(uv) ≤ k;
- (d) x_uv = 0 whenever d_u + d_v > m + k;
- (e) for all i < j with d_i = d_j > 0: (x_{i,c})_{c ∉ {i,j}} ≥_lex (x_{j,c})_{c ∉ {i,j}}.
  The columns c are taken in increasing order, and the first column is the most
  significant.

**Lemma 8 (symmetry break).** If G is a valid graph whose sorted degree sequence is
d, then some labelling of G satisfies C(d).

*Proof.*
- Let Λ be the labellings of G (bijections V → {0, …, n−1}) under which degrees are
  non-increasing along the labels. Under such a labelling, the vertex labelled i
  has degree d_i. Λ is non-empty: sort the vertices by degree.
- Write A for the adjacency matrix of a labelling. Let s(A) be its upper triangle
  read row by row: (A[0][1], A[0][2], …, A[0][n−1], A[1][2], …, A[n−2][n−1]).
- Choose A ∈ Λ with s(A) lexicographically largest. Λ is finite, so A exists.

Conditions (a), (b) and (c) hold for every labelling of G. (d) holds by Lemma 3:
the vertices labelled u and v have degrees d_u and d_v, and the non-isolated count
is m. For (e), fix i < j with d_i = d_j:

- Let B be A with labels i and j swapped: B[p][q] = A[π(p)][π(q)], where π = (i j).
  B is the same graph relabelled. Its degree sequence is unchanged because
  d_i = d_j, so B ∈ Λ and s(B) ≤ s(A).
- Where B and A differ:
  - If {p, q} ∩ {i, j} = ∅, then B[p][q] = A[p][q].
  - B[i][j] = A[j][i] = A[i][j].
  - For x ∉ {i, j}, B[x][i] = A[x][j] and B[x][j] = A[x][i].

  So the differing positions are {x, i} and {x, j} for the x in
  D = {x ∉ {i, j} : A[x][i] ≠ A[x][j]}.
- Positions are ordered by (smaller endpoint, larger endpoint). For fixed x,
  position {x, i} comes before {x, j}:
  - (x, i) < (x, j) if x < i;
  - (i, x) < (x, j) if i < x < j;
  - (i, x) < (j, x) if x > j.
- The position {x, i} moves later as x grows: (x, i) < (y, i) < (i, z) for
  x < y < i < z. So the first position where s(A) and s(B) differ is {x*, i},
  where x* = min D. There s(A) holds A[x*][i] and s(B) holds A[x*][j].
- s(A) ≥ s(B) therefore means: D is empty, or A[i][x*] = 1 and A[j][x*] = 0. This
  is exactly row i ≥_lex row j over the columns V ∖ {i, j} in increasing order. ∎

So if C(d) has no solution, no valid graph has degree sequence d. Conversely,
every solution of C(d) is a valid graph with degree sequence d, by (a), (b) and
(c). Condition (e) only removes labellings.

**The CNF encodes C(d) exactly.** Every auxiliary variable is introduced together
with clauses that are logically equivalent to "y ↔ f(earlier variables)". So each
assignment of the x variables extends to the auxiliaries in exactly one way. The
remaining clauses then hold exactly when the x assignment satisfies C(d). The
models of the CNF therefore correspond one-to-one to the labelled graphs that
satisfy C(d). The pieces are as follows.

- **Unary counter** (`unary_counter`), for literals ℓ_1 … ℓ_p up to a top value t.
  - r_{0,0} = ⊤, and r_{0,j} = ⊥ for j ≥ 1.
  - r_{i,0} = ⊤, and r_{i,j} ↔ r_{i−1,j} ∨ (r_{i−1,j−1} ∧ ℓ_i).
  - By induction on i, r_{i,j} is true exactly when at least j of ℓ_1 … ℓ_i are
    true.
  - Constants are simplified with the identities ⊤∨y = ⊤, ⊥∨y = y, ⊥∧y = ⊥ and
    ⊤∧y = y.
  - A general definition y ↔ a ∨ (b ∧ x) uses the clauses (¬a ∨ y), (¬b ∨ ¬x ∨ y),
    (¬y ∨ a ∨ b) and (¬y ∨ a ∨ x). The last two together say y → a ∨ (b ∧ x).
  - A conjunction y ↔ a ∧ b uses (¬y ∨ a), (¬y ∨ b) and (¬a ∨ ¬b ∨ y).
- **(a)** `exactly(row_u, d_u)`, where row_u is the n−1 variables x_uw. It uses a
  counter with t = min(d_u + 1, n − 1) and asserts r_{n−1, d_u} (if d_u ≥ 1) and
  ¬r_{n−1, d_u+1} (if d_u + 1 ≤ n − 1). Together these say the count is exactly
  d_u.
- **Triangle variables.** For a < b < c, t_abc ↔ x_ab ∧ x_ac ∧ x_bc, using the
  clauses (¬t ∨ x_ab), (¬t ∨ x_ac), (¬t ∨ x_bc) and (¬x_ab ∨ ¬x_ac ∨ ¬x_bc ∨ t).
  For a pair uv, Σ_w t_uvw equals b(uv) if x_uv holds, and 0 otherwise.
- **(b)** For each pair, the clause (¬x_uv ∨ ⋁_w t_uvw).
- **(c)** `at_most((t_uvw)_w, k)`: a counter with t = k + 1, and the unit ¬r_{n−2, k+1}.
  This says Σ_w t_uvw ≤ k, which is equivalent to x_uv → b(uv) ≤ k.
- **(d)** Unit clauses ¬x_uv.
- **(e)** `lex_at_least(a, b)`, over the columns c_1 < c_2 < …. It uses
  e_0 = ⊤ and e_t ↔ e_{t−1} ∧ (a_t ↔ b_t), written as the clauses (¬e_t ∨ e_{t−1}),
  (¬e_t ∨ ¬a_t ∨ b_t), (¬e_t ∨ a_t ∨ ¬b_t), (¬e_{t−1} ∨ ¬a_t ∨ ¬b_t ∨ e_t) and
  (¬e_{t−1} ∨ a_t ∨ b_t ∨ e_t). For every t it adds the clause
  (¬e_{t−1} ∨ a_t ∨ ¬b_t). So e_{t−1} is true exactly when a and b agree on the
  first t − 1 columns, and the clause says "if they agree before t, then
  a_t ≥ b_t".
  - This is equivalent to a ≥_lex b. If a ≠ b, let t* be the first column where
    they differ: they agree before t*, so a_{t*} = 1 and b_{t*} = 0. For t > t*
    the clause is vacuous. If a = b, every clause holds.
  - Conversely, if a ≠ b, the clause at t* forces a_{t*} = 1 > b_{t*}.

The CNF is produced deterministically from (n, k, d). Its SHA-256 is recorded
with each result, so it can be rebuilt and checked again.

## Part C. What is trusted

- **Must be correct:** `seqgen.py` (exhaustiveness, Part A), `encode.py` (Part B),
  and `drat-trim`, which checks each proof against the CNF that we wrote.
- **Not trusted:** CaDiCaL. Its UNSAT answers count only with a verified DRAT
  proof, and its SAT answers only after `checker.py` accepts the decoded graph.
- **`checker.py`** shares no code with the search. It reads `n m` and m edges,
  rejects loops, repeated edges and out-of-range vertices, computes every book
  size from neighbour sets, and requires all of them in [1, k] (and at least the
  claimed number of edges, if one is given).
- **`brute.c`** shares no code with the search either. It computes M_k(n) and the
  set of realised degree sequences directly. It enumerates all labelled graphs
  (n ≤ 8), or reads all graphs up to isomorphism from `nauty-geng` (n ≤ 10).

## Controls (`controls.sh`, which prints PASS/FAIL per control)

The log of the full control run is `controls/controls.log`.
The list:

1. **Brute force against itself and published values.** Labelled enumeration and
   geng agree for n = 7, 8 and every k. Brute-force M_1(n) for n = 3…10 equals the
   published 3, 3, 6, 6, 9, 12, 18, 18.
2. **Sequence lists.** `seqgen` equals the naive `seqcheck` for (13,3,46),
   (14,2,45), (15,3,61), (12,1,28) and (16,3,65).
3. **Pipeline against brute force**, for every n = 4…9 and k = 1…n−2, and for
   n = 10 with k ≤ 4. The pipeline runs with E = 1, so every possible degree
   sequence is a case. Two things must match:
   - M_k(n) found by the pipeline equals the brute-force value;
   - the set of SAT cases equals the set of degree sequences of valid graphs found
     by brute force.

   The second check tests Lemmas 1–8 and the encoding one case at a time: no
   realisable sequence is filtered out or refuted, and no unrealisable one is
   satisfied.
4. **Published values**, each run at E = the published value with the same
   machinery as for n = 16:
   - M_1(n) for n = 3…14;
   - M_2(13, 14, 15) = 39, 44, 51;
   - M_3(13, 14, 15) = 45, 52, 60;
   - optionally M_2(16) = 57, with `WITH_M2_16=1`.

   Each must give exactly the published value. Every case with more edges must be
   UNSAT with `s VERIFIED`, there must be a verified witness at the value, and the
   witness is checked once more by `checker.py`.
5. **Witness damage that must fail**, for the witnesses of M_3(15), M_2(15) and
   M_1(14):
   - the checker accepts the witness itself;
   - it rejects every graph made by adding one non-edge. Because M is the maximum,
     some book size must then leave [1, k];
   - it rejects every graph made by removing one edge, against the claimed count;
   - for k = 1 it rejects every removal on book sizes alone, since a book size
     drops to 0;
   - it rejects a loop and a repeated edge.
6. **Proof damage that must fail.** A text DRAT proof for an UNSAT n = 15 case
   verifies. Three damaged copies are rejected by drat-trim: the first half only,
   the last quarter of the lemmas removed, and a random fifth of the lemmas
   removed. So is the proof of another case checked against this CNF.
7. **Mutants that must fail.** These are two wrong encoders:
   - `no-lower-bound` drops (b);
   - `book-plus-one` uses k + 1 in (c).

   For n = 7 and 8, both must disagree with brute force for some k.

## Running

```
bash run.sh [n k E]        # defaults: params.env if present, else 16 3 65
WORKERS=8                  # parallel cases (each runs one solver or drat-trim at a time)
```

- **Output.** Everything is written under `runs/n{n}-k{k}-E{E}/`:
  - `cases.txt`;
  - `results/<case>.json`, one per decided case, written atomically;
  - `results/<case>.witness` for SAT cases;
  - `log.jsonl`, `driver.log`, `provenance.txt` (tool version and SHA-256 of the
    sources) and `summary.txt`.
- **Resuming.** Running it again skips every case that already has a result. The
  CNF and proof files of interrupted cases are deleted and those cases are redone.
- **Disk.** A case's proof is deleted right after drat-trim checks it, and only its
  SHA-256, its size and the verdict are kept.
- **Failures.** A case whose proof fails is recorded as unverified and is not
  retried. `summary.txt` then reports `RESULT failed`.
- Run every test under `taskset -c 0-7 nice -n 10`.

## Files

- `seqgen.py`: case list (Part A). `seqcheck.py`: naive enumerator, used only to
  cross-check it.
- `encode.py`: CNF for one case (Part B). The `mutant` argument is used only by
  the controls.
- `solve_case.py`: runs one case (encode, CaDiCaL, drat-trim or checker, JSON
  record).
- `driver.py`: runs the cases in parallel and resumably.
- `summarize.py`: turns the results into the conclusion.
- `run.sh`: the full run.
- `checker.py`: independent witness checker.
- `brute.c`: brute force.
- `controls.py` and `controls.sh`: the controls. `controls/controls.log` is the
  log of the last full control run (101 PASS, 0 FAIL).
- `timing.py`: timing statistics and the projected wall time for a run folder.
- `witnesses/`: verified witnesses found by this program, in the format `n m`
  followed by one edge `u v` per line:
  - M_3(14) ≥ 52, M_2(15) ≥ 51, M_3(15) ≥ 60;
  - **M_3(16) ≥ 64**: 8-regular, book sizes 2 and 3.
  - **M_3(17) ≥ 71** (`n17-k3-71edges.txt`): degrees 10² 9² 8¹³, book sizes 1, 2
    and 3.

## Measurements

All runs used 8 workers on cores 0–7 under `nice -n 10`. The server was shared,
with a load average of 15–25, so the times are pessimistic. CPU per
case is encode + solve + drat-trim.

| run | cases | measured | CPU per case (mean / max) | projection on 8 workers |
|---|---|---|---|---|
| n=16 k=3 E=65 | 5087 | random 600 (seed 1600), all UNSAT and verified, 36.8 s wall | 0.47 s / 3.8 s | **about 5 min** (10 min with margin) |
| n=16 k=3 E=64 (adds the 3079 cases with 64 edges) | 8166 | random 300 of the 64-edge cases (seed 1664), 43.9 s wall, 2 SAT; witness search over the most regular 64-edge cases: SAT within 12 s | 1.14 s / 12.2 s on the 64-edge cases | about 12 min (7 + 5), and gives M_3(16) exactly |
| n=16 k=2 E=57 (control M_2(16)=57) | 31261 | random 400, 36.7 s wall | 0.72 s / 8.2 s | about 0.8 h |

Proofs are small. The largest was 1.4 MB for n = 16, and
each is deleted after checking, so the disk is not a constraint.

Timings of the earlier samples, before the final code (same CNF, checked by
SHA-256): 400 random n=16 k=3 E=65 cases at 0.65 s per case under heavier load
(projection 7 min), and 54 evenly spaced cases at 0.25 s per case.

## Other commands

```
bash run.sh 16 3 65   # proves M_3(16) <= 64 (the claim the spec asks for)
bash run.sh 16 3 64   # alternative: proves M_3(16) = 64 in one run (witness plus refutation of >= 65)
bash run.sh 16 2 57   # control: should end with RESULT M_2(16) = 57
```

Without arguments, `run.sh` reads `N=…`, `K=…`, `E=…` and `WORKERS=…` from a
`params.env` next to it; the default is 16 3 65. The `params.env` here is the
one of the n = 16 run (5 workers). The first command above is the run reported
in the top-level README, and the third is the extra control reported there; the
other two were not run in full. CaDiCaL and drat-trim are taken from the PATH unless the
environment variables `CADICAL` and `DRAT_TRIM` give their paths.
