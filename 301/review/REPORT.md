# Referee report: Erdős #301, claimed values f(99) … f(139)

Referee: an AI model (Claude, Anthropic), working as an independent referee. No human has reviewed this report.
Work done on 2026-12-31. All programs were written from the definition by the referee; the claimants' code was not read.
Programs are in `src/`, logs in `logs/`, small hand-made test files in `controls/`.

Notation. A relation in [N] = {1, …, N} is a set R = {a, b_1, …, b_k} of distinct integers in [N], k ≥ 2, with
1/a = 1/b_1 + … + 1/b_k. A ⊆ [N] is free if it contains no relation; f(N) is the largest size of a free set.
L = lcm(1, …, N). gpf(x) is the largest prime factor of x, with gpf(1) = 1. For a prime P, e_P = ⌊log_P N⌋ = v_P(L).

## 1. Methods

### 1.1 Basic facts used everywhere

**Fact A (the left-hand side is the minimum).** If 1/a = Σ_{i≤k} 1/b_i with k ≥ 2, then every b_i > a, because
1/b_i < Σ_j 1/b_j = 1/a. So a set R with |R| ≥ 3 is a relation iff 1/min R = Σ_{x∈R, x≠min R} 1/x, equivalently
Σ_{x∈R} L/x = 2·L/min R. Sets of size 2 are never relations (1/a = 1/b forces a = b).

**Fact B.** A ⊆ [N] is free iff for every a ∈ A there is no S ⊆ T_a := {x ∈ A : x > a} with Σ_{x∈S} 1/x = 1/a.
(By Fact A every relation inside A has this form with a = its minimum; |S| ≥ 2 is automatic since S = ∅ gives 0
and S = {b} gives 1/b < 1/a.)

**Fact C.** f(N−1) ≤ f(N) ≤ f(N−1) + 1. A free set in [N−1] is free in [N]; removing N from a free set in [N]
leaves a free set in [N−1].

**Fact D (hitting sets).** Let every line of a pool be a relation in [N]. If no H ⊆ [N] with |H| ≤ K meets every
line, then f(N) ≤ N − K − 1. Proof: if A is free with |A| ≥ N − K, then H = [N] \ A has |H| ≤ K, and every relation
R has R ⊄ A, i.e. R ∩ H ≠ ∅; in particular H meets every line.

**Fact E (reductions of a hitting-set instance).** (i) H meets every line iff H ∩ V meets every line, where V is
the union of the lines; so H may be restricted to V. Every solver uses (i): only vertices that occur in some line get
a bit or a variable. (ii) If line e ⊆ line e', meeting e implies meeting e'; so deleting every line that contains
another line (keeping one copy of duplicates) does not change the family of hitting sets. Only `hs` (and
`gen_cnf2.py` with option `min`, used in timing tests) use (ii); `hs2` and the certified SAT runs keep every line.

### 1.2 Checking pool lines: `src/check_lines.py`

Each line is parsed as a list of integers and accepted iff: at least 3 entries, all distinct, all in [1, N], and
Fraction(1, min) == Σ Fraction(1, b) over the other entries (Python `fractions`, exact). It also counts duplicate
lines. By Fact A this is exactly "the line is a relation in [N]".

### 1.3 Deciding freeness, program 1: `src/free.c` (C, GMP)

**Layer lemma.** Suppose S ⊆ T_a and Σ_{x∈S} 1/x = 1/a. For a prime P put
r_P = 1/a − Σ_{x∈S, gpf(x) ≥ P} 1/x. Then r_P = Σ_{x∈S, gpf(x) < P} 1/x, hence

1. r_P ≥ 0;
2. r_P ≤ Σ_{x∈T_a, gpf(x) < P} 1/x;
3. v_P(r_P) ≥ 0, because no x with gpf(x) < P is divisible by P, so r_P is a sum of fractions whose denominators
   are prime to P. In integers: R_P = L·r_P is an integer and P^{e_P} divides R_P (since v_P(L) = e_P).

**Search.** Fix a smoothness parameter s. For each a ∈ A (increasing), let G_P = {x ∈ T_a : gpf(x) = P} for every
prime s < P ≤ N (empty layers are kept, so that rule 3 is applied for every such P, including primes dividing a),
and Sm = {x ∈ T_a : gpf(x) ≤ s}. Depth-first search over the layers in decreasing P; at layer P every subset
U ⊆ G_P is tried, updating R ← R − Σ_{x∈U} L/x, starting from R = L/a (exact GMP integers). A child is discarded if

- (P1) R < 0, or
- (P2) R > Σ of L/x over all elements of later layers and of Sm, or
- (P3) P^{e_P} ∤ R.

At a leaf (all P > s done) R is divisible by D = Π_{P>s} P^{e_P} = L / L_s, where L_s = lcm{x ≤ N : gpf(x) ≤ s}
(D is a product of pairwise coprime prime powers that each divide R). The leaf succeeds iff k = R/D is a subset
sum of the integers {L_s/y : y ∈ Sm}, decided by an exact bitset DP on [0, ⌊L_s/a⌋] (k ≤ L_s/a because
R ≤ L/a). The DP records, for each reachable value, the item that first reached it, so a solution is reconstructed.

*Soundness.* Every success outputs an explicit S; the program checks Σ_{x∈S} L/x = L/a in GMP, and every reported
relation was re-checked by `src/verify_rels.py` (Python fractions; also checks membership in the set, distinctness,
range, minimality of a).

*Completeness.* If S exists, the branch U_P = S ∩ G_P survives P1–P3 at every layer by the layer lemma, and at its
leaf R = L·Σ_{x∈S∩Sm} 1/x, so k = Σ_{y∈S∩Sm} L_s/y is a subset sum and the leaf succeeds. Hence if no a succeeds,
A is free (Fact B). Prunings P1–P3 are the only prunings.

With s = 1 there is no DP (Sm ⊆ {1}, and 1 ∉ T_a): the search is purely layered. Runs used s ∈ {1, 5, 7, 11, 13}.

### 1.4 Deciding freeness, program 2: `src/free2.py` (Python, written separately)

Same layer lemma, different algorithm and code: layers for all primes P ≤ N (down to 2, no DP), processed
breadth-first with de-duplication of the integer states R (a dictionary R → parent), subset sums of each layer
bucketed by residue mod P^{e_P} so that only subsets satisfying P3 are enumerated; P1 and P2 as above. The set is
free iff 0 is never reached after the last layer for any a. A reached 0 is reconstructed through the parent links and
re-checked with Fractions. Completeness and soundness: as in 1.3 (each layer keeps every R that a true solution can
pass through).

### 1.5 Brute force used as ground truth for controls

- `src/brute.c` (N ≤ 24): enumerates all 2^N subsets, marks relations by Σ L/x = 2·L/min (64-bit exact, L ≤ 5.4e9),
  propagates "contains a relation" to supersets by a subset DP, and returns f(N) = largest unmarked subset; it also
  labels random subsets for comparison.
- `src/brute2.c` (any N, sets of ≤ 25 elements): for each a, enumerates every nonempty subset of T_a by Gray code,
  comparing Σ L/x with L/a modulo the primes 2^61 − 1 and 4611686018427387847. Exact equality implies equality
  modulo both primes, so no relation is missed; every modular hit is re-checked exactly in GMP.

### 1.6 Hitting sets

All three solvers decide: "is there H with |H| ≤ K meeting every line?"

**`src/hs.c` (solver 1).** Vertices of V as bits of a 128-bit mask; lines reduced by Fact E. A node holds the list
of lines not yet met, each reduced to its not-excluded vertices, and the remaining budget b.
- m = 0 lines left: success. b = 0 and m > 0: fail.
- Packing bound: greedily collect pairwise disjoint lines in list order (the list starts sorted by size and
  filtering keeps the order); if more than b, fail
  (each needs its own new vertex, and only not-excluded vertices can be used).
- Branching: take a shortest line e with vertices v_1, …, v_t (ordered by degree); child j puts v_j in H and
  excludes v_1, …, v_{j−1}. Every hitting set extending the node falls in exactly one child (j = first vertex of e
  in H). In a child, lines containing v_j are dropped, excluded vertices are removed from the rest, and an emptied
  line kills the child.
- A success is checked against every original line and the size bound before it is printed.

**`src/hs2.c` (solver 2, written separately).** No Fact-E reduction (full pool). Binary branching: unit lines
force their vertex (if the forced set is larger than b: fail); packing bound as above; degree bound: if d_1 ≥ d_2
≥ … are the degrees in the list of unmet lines, any t new vertices meet at most d_1 + … + d_t lines, so if the
smallest t with d_1 + … + d_t ≥ m exceeds b: fail; then pick the highest-degree vertex v of a shortest line and
branch v ∈ H / v ∉ H (in the second branch, a line that becomes empty kills it). Successes are checked against every
original line.

**SAT with checked proofs.** CNF (`src/gen_cnf.py`): one variable per vertex of V, one clause per pool line (all
lines, no reduction), and "at most K" by Sinz's sequential counter: s_{i,j} ("at least j of x_1..x_i"), clauses
(¬x_1 ∨ s_{1,1}), (¬s_{1,j}) for j ≥ 2, and for 1 < i < n: (¬x_i ∨ s_{i,1}), (¬s_{i−1,1} ∨ s_{i,1}),
(¬x_i ∨ ¬s_{i−1,j−1} ∨ s_{i,j}), (¬s_{i−1,j} ∨ s_{i,j}), (¬x_i ∨ ¬s_{i−1,K}); finally (¬x_n ∨ ¬s_{n−1,K}).
*Encoding soundness:* if H with |H| ≤ K meets every line, then x_i = [v_i ∈ H] and s_{i,j} = [|H ∩ {v_1..v_i}| ≥ j]
satisfy every clause (each clause is a true statement about counts, and the last kind holds because no prefix
reaches K + 1). So UNSAT implies that no such H exists. (`src/gen_cnf2.py` also has a totalizer, used only in
controls and in the from-scratch runs.)
CaDiCaL 1.7.3 was run with `--lrat=true --binary=false`, the proof streamed through a FIFO into the referee's own
checker `src/lratcheck.c`: it loads the CNF (clause ids 1..m), and for each lemma requires a fresh increasing id,
assigns the negation of the lemma, and walks the hint list requiring each hint clause to be present, not satisfied,
and unit (then propagating) until one is falsified; RAT hints (negative ids) are rejected outright; deletions must
name live clauses; success requires the empty clause to pass this check. Only RUP steps are accepted, so a
"VERIFIED UNSAT" means the CNF is unsatisfiable.

### 1.7 From-scratch recomputation: `src/cegar.py`

Implicit hitting-set loop with the referee's own programs, starting from an empty pool at N = 1: given f(N−1), look
for a free set of size f(N−1) + 1 by finding H, |H| ≤ N − f(N−1) − 1, meeting every relation found so far (oracle:
CaDiCaL with LRAT check, or `hs`); test [N] \ H with `free` (s = 7, one relation per possible minimum); if it is
free, f(N) = f(N−1) + 1 with that witness; otherwise add the relations found and repeat; if no H exists,
f(N) = f(N−1) (Facts C, D). Relations are carried over from N − 1 to N. The claimants' pools are not used.

## 2. Controls (all run before or alongside the main checks; all logs in `logs/`)

| # | control | expected | result |
|---|---|---|---|
| C1 | `brute` f(1..24) by exhaustive enumeration | OEIS A390394 | all 24 values equal (`logs/server/brute_f.txt`) |
| C2 | `free` (s = 1, 2, 3, 5, 7, 11, 13) on 3000 random subsets each of [22] and [24], labelled by `brute` | same labels | 14 runs × 3000 sets, 0 disagreements (2384/2504 non-free, 616/496 free) |
| C3 | `free2` on the same 6000 sets | same labels | 0 disagreements |
| C4 | 400 random 18–24-element subsets of the 80 vertices of pool_119, decided by `brute2` (exhaustive), `free` s = 11, `free` s = 1, `free2` | all equal | all equal (350 non-free, 50 free) |
| C5 | same with 400 subsets of the 85 vertices of pool_133, N = 137 (`free` s = 7, s = 1, `free2`, `brute2`) | all equal | all equal (355 non-free, 45 free) |
| C6 | 400 near-witness sets at N = 119 (witness minus 0–12 elements plus 0–3 others) and 400 at N = 137 | `free` (two s values) = `free2`; every reported relation exact | all equal; 295 + 307 relations re-checked with Fractions, 0 bad |
| C7 (must fail) | witness_N ∪ {x} for every x ∉ witness_N, every N = 99..139 (1324 sets) | non-free if the claimed value is right | every set reported NOTFREE by both programs; every relation found by `free` re-checked exactly (`logs/server/plus_*.log`) |
| C8 (must fail) | 50 pool lines corrupted 5 ways (entry +1, repeated entry, truncated to 2, entry replaced by 100, minimum dropped) | non-relations rejected | 46 rejected; the 4 accepted are genuine relations (dropping 1 from {1, 2, 3, 10, 15} etc. leaves a relation), re-checked with Fractions; pool_99 read with N = 98: the 612 lines containing 99 rejected |
| C9 | `hs` and `hs2` vs brute-force minimum hitting set on 150 random hypergraphs (≤ 14 vertices) | equal minima | 0 mismatches each |
| C10 | `hs` and `hs2` minimum vs CaDiCaL (totalizer CNF) on 40 random sub-pools of pool_99 and 40 of pool_119 | SAT at the minimum, UNSAT one below | 0 mismatches each |
| C11 (must find) | `hs` and `hs2` with K + 1 = N − claimed f(N) on every pool | a hitting set exists | found and verified against every line, for 99..120 by both solvers; for 130, 132, 133, 138 a hitting set of size K + 1 is the complement of the witness (C12) |
| C12 | no pool line lies inside the witness, every pool (99..138) | 0 lines | 0 lines each (so [N] \ witness is a hitting set of size K + 1) |
| C13 | CaDiCaL on pool_99 with K = 26 | SAT | SAT in 0.09 s |
| C14 (must fail) | `lratcheck` on a genuine proof (N = 30 instance), the proof minus its last line, a changed hint, hints reversed, CNF with an id-shifting deletion, CNF with clause 1, 2, 3 or the cardinality root replaced by a tautology | only the genuine proof verifies | genuine: VERIFIED UNSAT; all 8 corrupted variants rejected (`logs/server/lratctl/`) |
| C15 | split runs of `hs`/`hs2` on pool_99 (3 jobs) | node totals add up to the unsplit run (plus the shared top) | 4,260,215 vs 4,259,653 and 5,155,544 vs 5,155,446 |
| C16 | from scratch (`cegar.py`, CaDiCaL oracle, every UNSAT step LRAT-checked), N = 1..74 | OEIS | all 74 equal; 19 UNSAT steps certified |
| C17 | from scratch with the `hs` oracle, N = 1..107 | OEIS for 1..74; claims for 99..107 | all equal (paused at N = 108 to free threads for rows 120..139; see 3.2) |

## 3. Results per N

Witness checks: `free` with s ∈ {1, 5, 7, 11, 13} for N ≤ 119 and s ∈ {1, 5, 7} for N ≥ 120 (s = 11 needs a
bitset of L_11/a bits, too large above 120), and `free2` (`logs/server/witness_checks*.log`). Every witness has exactly the claimed size, distinct
entries in [1, N], and is FREE in every run. Cost per witness: 1,150–2,460 search nodes, under 0.2 s.

Pool checks: every line of every pool (99, 102, 104, 105, 108, 114, 117, 119, 120, 130, 132, 133, 138; 404,542
lines in all) is a genuine relation in [N]; no duplicates (`logs/server/pool_lines*.log`). The stated K equals N − value − 1 in every row.

Status column: "confirmed by two programs" means the lower bound was confirmed by both freeness programs and the
upper bound by at least two of {`hs`, `hs2`, SAT + checked LRAT} (for rows "from N − 1", by the row it depends on).

<!-- TABLE START -->
| N | claim | witness (lower bound) | upper bound evidence | solver 1 `hs` | solver 2 `hs2` | SAT + LRAT | status |
|---|---|---|---|---|---|---|---|
| 99 | 73 | size 73, FREE by free.c, free2 (6 runs) | pool_99: no H with \|H\| ≤ 25 | NONE, 4,259,653 nodes, 3 s CPU | NONE, 5,155,446 nodes, 6 s CPU | UNSAT, LRAT checked (VERIFIED UNSAT), cadical 494 s | confirmed by two programs |
| 100 | 74 | size 74, FREE by free.c, free2 (6 runs) | f(99) + 1 = 74 | — | — | — | confirmed by two programs |
| 101 | 75 | size 75, FREE by free.c, free2 (6 runs) | f(100) + 1 = 75 | — | — | — | confirmed by two programs |
| 102 | 75 | size 75, FREE by free.c, free2 (6 runs) | pool_102: no H with \|H\| ≤ 26 | NONE, 4,664,973 nodes, 4 s CPU | NONE, 6,263,968 nodes, 10 s CPU | UNSAT, LRAT checked (VERIFIED UNSAT, 19,850,580 lemmas), cadical 1568 s | confirmed by two programs |
| 103 | 76 | size 76, FREE by free.c, free2 (6 runs) | f(102) + 1 = 76 | — | — | — | confirmed by two programs |
| 104 | 76 | size 76, FREE by free.c, free2 (6 runs) | pool_104: no H with \|H\| ≤ 27 | NONE, 10,587,840 nodes, 10 s CPU | NONE, 14,199,279 nodes, 24 s CPU | stopped at the 1 h limit, not counted (3.1) | confirmed by two programs |
| 105 | 76 | size 76, FREE by free.c, free2 (6 runs) | pool_105: no H with \|H\| ≤ 28 | NONE, 27,228,153 nodes, 25 s CPU | NONE, 35,969,292 nodes, 59 s CPU | not attempted (3.1) | confirmed by two programs |
| 106 | 77 | size 77, FREE by free.c, free2 (6 runs) | f(105) + 1 = 77 | — | — | — | confirmed by two programs |
| 107 | 78 | size 78, FREE by free.c, free2 (6 runs) | f(106) + 1 = 78 | — | — | — | confirmed by two programs |
| 108 | 78 | size 78, FREE by free.c, free2 (6 runs) | pool_108: no H with \|H\| ≤ 29 | NONE, 61,680,180 nodes, 58 s CPU | NONE, 81,970,033 nodes, 138 s CPU | not attempted (3.1) | confirmed by two programs |
| 109 | 79 | size 79, FREE by free.c, free2 (6 runs) | f(108) + 1 = 79 | — | — | — | confirmed by two programs |
| 110 | 80 | size 80, FREE by free.c, free2 (6 runs) | f(109) + 1 = 80 | — | — | — | confirmed by two programs |
| 111 | 81 | size 81, FREE by free.c, free2 (6 runs) | f(110) + 1 = 81 | — | — | — | confirmed by two programs |
| 112 | 82 | size 82, FREE by free.c, free2 (6 runs) | f(111) + 1 = 82 | — | — | — | confirmed by two programs |
| 113 | 83 | size 83, FREE by free.c, free2 (6 runs) | f(112) + 1 = 83 | — | — | — | confirmed by two programs |
| 114 | 83 | size 83, FREE by free.c, free2 (6 runs) | pool_114: no H with \|H\| ≤ 30 | NONE, 100,189,410 nodes, 85 s CPU | NONE, 129,452,050 nodes, 210 s CPU | not attempted (3.1) | confirmed by two programs |
| 115 | 84 | size 84, FREE by free.c, free2 (6 runs) | f(114) + 1 = 84 | — | — | — | confirmed by two programs |
| 116 | 85 | size 85, FREE by free.c, free2 (6 runs) | f(115) + 1 = 85 | — | — | — | confirmed by two programs |
| 117 | 85 | size 85, FREE by free.c, free2 (6 runs) | pool_117: no H with \|H\| ≤ 31 | NONE, 233,790,828 nodes, 186 s CPU | NONE, 293,079,692 nodes, 438 s CPU | not attempted (3.1) | confirmed by two programs |
| 118 | 86 | size 86, FREE by free.c, free2 (6 runs) | f(117) + 1 = 86 | — | — | — | confirmed by two programs |
| 119 | 86 | size 86, FREE by free.c, free2 (6 runs) | pool_119: no H with \|H\| ≤ 32 | NONE, 444,045,666 nodes, 387 s CPU | NONE, 565,671,415 nodes, 905 s CPU | not attempted (3.1) | confirmed by two programs |
| 120 | 86 | size 86, FREE by free.c, free2 (4 runs) | pool_120: no H with \|H\| ≤ 33 | NONE, 594,721,332 nodes, 584 s CPU | NONE, 760,640,748 nodes, 1365 s CPU | not attempted (3.1) | confirmed by two programs |
| 121 | 87 | size 87, FREE by free.c, free2 (4 runs) | f(120) + 1 = 87 | — | — | — | confirmed by two programs |
| 122 | 88 | size 88, FREE by free.c, free2 (4 runs) | f(121) + 1 = 88 | — | — | — | confirmed by two programs |
| 123 | 89 | size 89, FREE by free.c, free2 (4 runs) | f(122) + 1 = 89 | — | — | — | confirmed by two programs |
| 124 | 90 | size 90, FREE by free.c, free2 (4 runs) | f(123) + 1 = 90 | — | — | — | confirmed by two programs |
| 125 | 91 | size 91, FREE by free.c, free2 (4 runs) | f(124) + 1 = 91 | — | — | — | confirmed by two programs |
| 126 | 92 | size 92, FREE by free.c, free2 (4 runs) | f(125) + 1 = 92 | — | — | — | confirmed by two programs |
| 127 | 93 | size 93, FREE by free.c, free2 (4 runs) | f(126) + 1 = 93 | — | — | — | confirmed by two programs |
| 128 | 94 | size 94, FREE by free.c, free2 (4 runs) | f(127) + 1 = 94 | — | — | — | confirmed by two programs |
| 129 | 95 | size 95, FREE by free.c, free2 (4 runs) | f(128) + 1 = 95 | — | — | — | confirmed by two programs |
| 130 | 95 | size 95, FREE by free.c, free2 (4 runs) | pool_130: no H with \|H\| ≤ 34 | NONE, 910,756,744 nodes, 1018 s CPU, 3 split jobs | NONE, 1,148,287,725 nodes, 2429 s CPU, 2 split jobs | not attempted (3.1) | confirmed by two programs |
| 131 | 96 | size 96, FREE by free.c, free2 (4 runs) | f(130) + 1 = 96 | — | — | — | confirmed by two programs |
| 132 | 96 | size 96, FREE by free.c, free2 (4 runs) | pool_132: no H with \|H\| ≤ 35 | NONE, 1,487,416,646 nodes, 1647 s CPU, 3 split jobs | NONE, 1,855,101,148 nodes, 3748 s CPU, 2 split jobs | not attempted (3.1) | confirmed by two programs |
| 133 | 96 | size 96, FREE by free.c, free2 (4 runs) | pool_133: no H with \|H\| ≤ 36 | NONE, 3,475,920,868 nodes, 3825 s CPU, 3 split jobs | NONE, 4,455,834,715 nodes, 8749 s CPU, 2 split jobs | not attempted (3.1) | confirmed by two programs |
| 134 | 97 | size 97, FREE by free.c, free2 (4 runs) | f(133) + 1 = 97 | — | — | — | confirmed by two programs |
| 135 | 98 | size 98, FREE by free.c, free2 (4 runs) | f(134) + 1 = 98 | — | — | — | confirmed by two programs |
| 136 | 99 | size 99, FREE by free.c, free2 (4 runs) | f(135) + 1 = 99 | — | — | — | confirmed by two programs |
| 137 | 100 | size 100, FREE by free.c, free2 (4 runs) | f(136) + 1 = 100 | — | — | — | confirmed by two programs |
| 138 | 100 | size 100, FREE by free.c, free2 (4 runs) | pool_138: no H with \|H\| ≤ 37 | NONE, 3,764,161,787 nodes, 4557 s CPU, 2 split jobs | NONE, 4,715,859,970 nodes, 10466 s CPU, 5 split jobs | not attempted (3.1) | confirmed by two programs |
| 139 | 101 | size 101, FREE by free.c, free2 (4 runs) | f(138) + 1 = 101 | — | — | — | confirmed by two programs |
<!-- TABLE END -->

### 3.1 SAT runs with checked proofs

| pool | K | CNF | CaDiCaL | proof | referee's LRAT check |
|---|---|---|---|---|---|
| 99 | 25 | 1,639 vars, 9,975 clauses (all 6,787 lines + sequential counter) | UNSAT, 494 s | 2.2 GB text LRAT (written to disk, deleted after the check) | VERIFIED UNSAT in 24 s |
| 102 | 26 | 1,837 vars, 13,716 clauses | UNSAT, 1,568 s | streamed through a FIFO | VERIFIED UNSAT: 19,850,580 lemmas, 470,488,090 hint steps |
| 104 | 27 | (same construction) | stopped unanswered after 3,204 s at the one-hour limit set by the coordinator | — | not counted |

SAT was not attempted for 105 and above: running time grew about threefold from 99 to 102, and the B&B solvers were
far faster. Two further CaDiCaL runs on pool_99 without proofs (inclusion-minimal lines with sequential counter:
UNSAT in 539 s; with totalizer: stopped after 10 min) only served to compare encodings.

### 3.2 Recomputation from scratch (claimants' pools not used)

- R1: N = 1..74, CaDiCaL oracle, every UNSAT step LRAT-checked: equals OEIS A390394 at every N.
- R2: N = 1..107, `hs` oracle: equals OEIS for 1..74 and the claims for 99..107 (f(75..98) =
  55, 56, 56, 56, 57, 58, 59, 60, 61, 61, 62, 63, 64, 65, 66, 66, 67, 68, 69, 70, 71, 71, 72, 73). The referee's own
  pool at N = 107 has 6,264 relations.
- R2b: N = 108 onwards, `hs` oracle, resumed from the referee's own pool at N = 107: after 329 iterations (53 min,
  7,377 relations) N = 108 was still open: every hitting set found had a non-free complement, so no free set of
  79 elements was found, but the search for one was not finished. Stopped when the main checks ended; not counted.
- R3: N = 119 directly (search for a free set of 87 elements), `hs` oracle, starting from the referee's own pool at
  N = 104: ran 2 h 15 min, ended with 3,481 inclusion-minimal relations, found no free set of 87 elements, and was
  stopped unfinished. Not counted.

These runs use the same freeness programs and hitting-set solvers as above, so they are not independent of them;
they show that the claimed values also follow from relations the referee found on its own, without the pools.

### 3.3 Program versions

`hs2` gained an optional split argument during the work (source `src/hs2.c`, binary `hs2s`); with no split
arguments the search is unchanged, and the runs for 99..120 used the earlier binary. `cegar.py` was changed once
(the `hs` oracle no longer reduces lines in Python, and a progress file was added); R1, R2 and R3 used the earlier
version (`src/cegar_v1.py`), R2b the later one (`src/cegar.py`).

### 3.4 Chain of inequalities

Checked mechanically by `src/chain_check.py` from the claims table: every row with a pool
has K = N − value − 1, so Fact D gives f(N) ≤ value; every "from N = N − 1" row has value = value(N − 1) + 1,
so Fact C gives f(N) ≤ value; every witness gives f(N) ≥ value. Fact C also holds between consecutive lower bounds
(values never decrease, never jump by more than 1).

## 4. Verdict

Every claim in the table, N = 99 … 139 (41 rows), is confirmed by two programs:

- lower bounds: each witness has the claimed size and is free according to both `free.c` (several smoothness splits)
  and `free2.py`; adding any missing element creates a relation, which was checked exactly;
- upper bounds: every line of the 13 pools is a genuine relation, and neither `hs` nor `hs2` finds a hitting set of
  the stated size for any pool (99, 102, 104, 105, 108, 114, 117, 119, 120, 130, 132, 133, 138). For 99 and 102 a
  third, certificate-backed check agrees: CaDiCaL returned UNSAT with an LRAT proof that the referee's own checker
  verified;
- the chain of inequalities was checked mechanically (`logs/chain_check.log`: 41 × EXACT).

The recomputation from scratch agrees: f(1..74) with LRAT-checked steps equals OEIS A390394, and f(1..107) with
the `hs` oracle equals OEIS and the claims at 99..107.

Disagreements: none. No program reported a non-free witness, an invalid pool line, a hitting set of the stated size
or a broken step in the chain.

Not done, or done only in part (none of these is needed for the verdict):
- proof-logged SAT for pools 104 … 138. The 104 run was stopped unanswered at the one-hour limit, and 105 and above
  were not attempted. For those pools the upper bound rests on the two B&B solvers, whose "no hitting set" answers
  are not certificates a third party can check. Their correctness rests on the proofs in 1.6 and on controls C9–C11
  and C15;
- recomputation without the claimants' pools: it reached N = 107 (and N = 74 with LRAT-checked steps), while the
  attempts at 108 and 119 were stopped unfinished;
- `free` with s = 11 above N = 119 (memory); the s ∈ {1, 5, 7} runs and `free2` cover those witnesses.

NO REFUTATION FOUND
