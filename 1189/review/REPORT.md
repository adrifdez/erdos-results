# Referee report: Erdős problem 1189 (ii), 28 moduli

Referee: Claude (Anthropic), working as an independent subagent on 2026-12-31/2027-01-01. Nobody has
reviewed this report. As instructed, I read only `review/claims.md` and `review/data/*` and no other
participant's code. All code below is mine and lives in `review/referee/code/`. Logs and outputs are in
`review/referee/logs/`.

## Verdicts

| Claim | Verdict | How it was decided |
|---|---|---|
| (A) W∖{2,4,6} | not a covering set (confirmed) | exhaustive search `solver3`, 86 666 272 A0 leaves, 84 s |
| (A) W∖{2,3,4} | not a covering set (confirmed) | 173 332 544 A0 leaves, 161 s |
| (A) W∖{2,3,5} | not a covering set (confirmed) | 681 942 400 A0 leaves, 410 s |
| (A) W∖{2,3,6} | not a covering set (confirmed) | 114 041 600 A0 leaves, 98 s |
| (A) W∖{2,3,8} | not a covering set (confirmed) | 107 919 040 A0 leaves, 96 s |
| (A) W∖{2,3,10} | not a covering set (confirmed) | 681 942 400 A0 leaves, 418 s |
| (B) | confirmed | all 12 witnesses cover Z/5040; each is a proper subset of one of W∖{2,3,z}, z ∈ {9,15,18,20}; all four reached |
| (C) | confirmed, with one cosmetic data flaw | Lemmas 1 and 2 re-proved below; W(y) recomputed; enumeration redone: no survivor for y < 80, exactly the ten sets for y = 80 |
| (D) | confirmed | (A) + (B) + (C) rule out every irreducible 28-set with max ≤ 83, so m(28) ≥ 84 |

Full per-set statistics are in the table in section 4.

## 1. The search for claim (A): design and proofs

All six sets have lcm L = 5040 = 2^4·3^2·5·7. The program is generic (any finite set of moduli > 1)
and is the one that was checked against brute force in section 2.

### 1.1 Notation

Let S be the set of moduli, L = lcm(S). Let P be the product of the primes p with p ∥ L, and Q = L/P,
so gcd(P, Q) = 1. If P > 1, let q be the largest prime factor of P and P_r = P/q. (Here P = 35, q = 7,
P_r = 5 and Q = 144.) For m ∈ S write d = gcd(m, P) and m0 = m/d. Since p^2 ∤ m for p | P, m0 | Q.
The moduli fall into three types:

* A0: d = 1, so m | Q (here the divisors of 144 in S);
* row moduli: d > 1 and q ∤ d (here the multiples of 5 that are not multiples of 7);
* column moduli: q | d (here the multiples of 7). Among them, the *E-moduli* have gcd(m, P_r) > 1 (here 35
  and 70). The others are *pure* (here 7, 14, …, 63).

By the CRT, n ↦ (c', x, z) = (n mod P_r, n mod q, n mod Q) is a bijection Z/L → Z/P_r × Z/q × Z/Q, and a
residue a mod m corresponds bijectively to (a mod gcd(m,P_r), a mod gcd(m,q), a mod m0). Moreover
n ≡ a (mod m) iff c' ≡ a (mod gcd(m,P_r)), x ≡ a (mod gcd(m,q)) and z ≡ a (mod m0). I call c' the row,
x the column and z the Q-coordinate. An A0 modulus ignores row and column. A row modulus picks one row
class and a class mod m0, and ignores the column. A column modulus picks a column, a class mod m0 and,
if it is an E-modulus, a row class.

### 1.2 Lemma A (A0 first)

For residues of the A0 moduli let C0 = Z/Q ∖ ∪_{m∈A0} (a_m mod m). Then S covers Z if and only if there
are A0 residues such that the row and column moduli cover the set of points {(c', x, z) : z ∈ C0}.

*Proof.* An A0 modulus covers (c', x, z) iff z ≡ a_m (mod m). The points with z ∉ C0 are covered by A0.
No point with z ∈ C0 is covered by A0, so these must be covered by the other moduli. ∎

The search therefore enumerates A0 residues, computes C0, and solves the "N-problem" for C0.
Distinct A0 assignments with the same C0 give the same N-problem, so each C0 is solved once (exact
hash-set deduplication; this is only a cache).

### 1.3 Lemma B (tree symmetry on the Q-coordinate)

For each p^e ∥ Q let T_p be the rooted p-ary tree of depth e whose nodes at depth i are the residues
mod p^i, the children of v mod p^i being v + j·p^i mod p^{i+1} (j = 0..p−1). The leaves are Z/p^e, and
the leaves below a depth-i node form one residue class mod p^i. Let G be the product of the automorphism
groups of these trees. G acts on Z/Q ≅ Π Z/p^e coordinatewise and fixes rows and columns.

*Claim.* Every g ∈ G maps every residue class mod m (m | L), viewed inside Z/L, onto a residue class mod
the same m. Hence if residues (a_m) cover Z/L, so do the images (g·a_m), with the same moduli.

*Proof.* A class mod m is {c' in a fixed class mod gcd(m,P_r)} × {x in a fixed class mod gcd(m,q)} ×
Π_p {leaves below a fixed node of depth v_p(m0) of T_p}. g fixes the first two factors and maps each node
to a node of the same depth. ∎

### 1.4 Lemma C (A0 enumeration hits every G-orbit)

The A0 moduli are assigned in a fixed order (increasing). For the modulus being assigned, its node in each
tree T_p (depth v_p(m)) is chosen by walking down from the root. At each step a child is *touched* if some
already assigned modulus has its T_p-node in the closed subtree of that child. The walk may go to any
touched child, or to the first untouched child only. The choices in different trees are independent.

*Claim.* For every full A0 assignment α there is g ∈ G such that g·α is one of the enumerated leaves.

*Proof.* Induction on the number i of moduli already placed. Suppose g_{i−1}·α agrees with an enumerated
path on the first i−1 moduli. Let H be the set of g ∈ G that fix every T_p-node of those i−1 moduli.
Swapping the subtrees of two untouched siblings w, w' (in one tree) lies in H: no assigned node lies in
either subtree, and every assigned node is an ancestor of both or disjoint from both, so it is fixed.
Walk down the path of the i-th node n in T_p. At the first step where n goes into an untouched child w
that is not the first untouched child w1, apply the swap w ↔ w1. From then on every node below is
untouched, so at each further level a swap of untouched siblings moves the path to the first child. Each
swap fixes the already chosen ancestors. Doing this in every tree gives h ∈ H with h·n on an enumerated
branch, and h fixes the first i−1 nodes. Put g_i = h·g_{i−1}. ∎

With Lemma B this proves: if S covers, the search meets an A0 assignment that extends to a covering. G has
order 2^15·6^4 = 42 467 328 here, so this is the main reduction.

### 1.5 Lemma D (columns are independent bins)

Fix C0 and the residues of all row moduli. Let T_D be the set of (c', z) with z ∈ C0 not covered by any
row modulus (T_D does not depend on the column x). Then the covering can be completed by the column
moduli iff there are pairwise disjoint sets H_0, …, H_{q−1} of column moduli such that each H_x can
cover T_D, where a column modulus covers {(c', z) : c' ≡ r (mod gcd(m,P_r)), z ≡ s (mod m0)} for a free
choice of (r, s).

*Proof.* The points of column x are {(c', x, z)}. Row and A0 moduli treat all columns alike, so in every
column exactly T_D is left. A column modulus acts in one column only, namely x = a mod q. Let H_x be the
moduli that choose column x. Conversely, given disjoint H_x, give each modulus of H_x the column x and the
(r, s) it uses; the moduli that are not used get any residue. ∎

Feasibility is monotone: if T_D ⊆ T' and T' is feasible, so is T_D. The oracle decides it exactly. For
every subset H of the column moduli, H "can cover T_D" is decided by a complete first-uncovered-point
search (the first uncovered point must be covered by some unused modulus of H, through it). Monotonicity
in H is used as a shortcut: ok[H] = ok[H∖{b}] for some b, or the search. Then a subset DP computes the
largest number of pairwise disjoint ok-subsets (the lowest element is either unused or lies in an
ok-subset), and feasibility means that number is ≥ q. Results are cached by T_D.

### 1.6 Lemma E (row search is complete)

For a fixed C0 the rows are searched by depth-first search over the points (c', z), c' ∈ Z/P_r, z ∈ C0,
in row-major order. At the first point that is neither covered nor committed it branches:

1. for each unassigned row modulus m_i (in index order) whose class through the point is not forbidden:
   give m_i that class; in the later branches, that class of m_i is forbidden;
2. finally, "commit" the point: forbid the class through it for every unassigned row modulus, add the
   point to T_D, and go on only if the oracle accepts T_D.

At a node where everything is covered or committed, the oracle has accepted the current T_D, so Lemma D
gives a covering. Conversely, let β be row residues for which T_D(β) is feasible. Follow the branch that
agrees with β: at each point, the smallest-index unassigned modulus that covers it under β, or the commit
if there is none. Every forbidden class is one that β does not use. The committed points are points
that β does not cover, so the current T_D is contained in T_D(β) and the oracle accepts it, by
monotonicity. So that path reaches a success leaf. ∎ (The branches partition the search space, so
each row assignment is visited at most once.)

### 1.7 Lemma F (pruning bounds)

These are used only when P_r is prime (true here). Then every row modulus and every E-modulus lies in a
single row. For a final configuration and a row y let V_y = ∩_x U_{x,y}, where U_{x,y} is the union of
the classes mod m0 (in Z/Q) of the column moduli in column x that reach row y: all pure moduli of
column x, and the E-moduli of column x whose row is y. By Lemma D, T_D ∩ row y ⊆ V_y.

*Capacity vectors.* The program enumerates every set partition of the column moduli into exactly q
nonempty blocks (the columns), every assignment of the E-moduli to rows up to renaming rows (restricted
growth strings), and every choice of classes. For each it records the vector (|V_y|)_y sorted in
decreasing order and keeps the Pareto-maximal vectors. Restricting to q nonempty blocks that use all
moduli loses nothing. With an empty column, V_y = ∅ for every y, which every vector dominates. Adding an
unused modulus to some column only enlarges the unions. So the final configuration's sorted vector is
dominated componentwise by a recorded vector. Here the Pareto set is
{(6,6,2,2,2), (8,8,0,0,0), (12,2,2,2,2), (20,0,0,0,0)} for every one of the six sets (and for the
controls).

*Bound.* At a node in row y, rows < y are complete, so their commit counts are final. For a recorded vector
v, match the complete rows to entries of v greedily, smallest commit count first, each to the smallest
unused entry ≥ it. An exchange argument shows this succeeds whenever any matching does, and that its set
of unused entries R dominates the unused set of any other matching. Replace the entry used by c_i with
the greedy one: either swap with a later item, or free a larger entry. Let U_y be the open points of
row y and cap(m) = max_s |C0 ∩ (s mod m0)|. Let best(m) be the largest number of open points of row y in
one allowed class of m. Every final row-y commit fits in its entry ≤ max R, and the commits in the
current and the fresh rows together are at most ΣR. Each unassigned modulus ends in one row and covers at
most cap(m) points there. Hence a branch can succeed only if, for some v:
commits_y ≤ max R, Σ best(m) ≥ |U_y| − (max R − commits_y), and
Σ cap(m) ≥ |U_y| + (#fresh rows)·|C0| − (ΣR − commits_y).
If no v passes, the node is pruned. At the root this becomes Σ cap ≥ |C0| − max v and
Σ cap ≥ P_r·|C0| − Σv. The older bounds are also kept. They are weaker and follow from the same facts:
ĉ = max single-row |V_y| = 20, ĉ0 = the same with pure moduli only = 2, and at most e = 2 rows (those
holding an E-modulus) exceed ĉ0.

ĉ, ĉ0 and the Pareto set are computed by exhaustive enumeration. Its only pruning is the branch-and-bound
"current intersection ≤ best so far" in the max computation. A work cap falls back to the trivial value
Q, or to no Pareto bound, which is always safe. The cap was not hit for the target sets: the Pareto set
is printed in each output line.

### 1.8 Lemma G (row symmetry) and the row memo

If P_r is prime, rows are interchangeable. Permuting rows maps coverings to coverings, preserves C0, and
preserves oracle feasibility, because the column moduli can follow the rows. Along the path of Lemma E that
follows β, the set of moduli the search actually assigns in row y depends only on what β puts in row y.
The points of row y are visited in a fixed z-order, and moduli of other rows never cover them. Let
key(y) be the smallest index assigned in row y (∞ if none). Sort the rows of β by key. This gives a
covering whose path has strictly increasing keys, with the rows without moduli last. So it is enough to
let row y use only moduli with index > key(y−1), and none if key(y−1) = ∞.

Row memo: at the first point of a fresh row y the remaining subproblem depends only on (y, set of
assigned moduli, key(y−1), T_D). Forbidden classes from earlier rows belong to earlier rows and cannot be
used later. Failures are cached per C0 under that key.

### 1.9 Soundness of a "covers" answer

When the program reports a covering, it rebuilds all residues by the CRT and checks the covering over
the whole period. Every COVERS answer in this report has `verified=yes`.

## 2. Validation of the search

| Test | Instances | Covering | Disagreements | Witnesses verified |
|---|---|---|---|---|
| plain brute force (`brute.cpp`: all residue tuples, no pruning), random subsets of divisors of 25 bases, product of moduli ≤ 4·10^6 | 2 706 distinct | 105 | 0 | all |
| plain first-uncovered-point DFS (`ref_dfs.cpp`, only the trivial density cut), random medium sets (5–10 moduli, L ≤ 5040, many with P = 35, 105, 15, 70 and Q = 4…144) | 1 198 | 189 | 0 | all |
| total for `solver3` (16 sets appear in both families) | 3 888 distinct | 292 | **0** | 333/333 output lines |

Of these lines, 1 610 used the Pareto bound (P_r prime with column moduli), including 85 covering ones.
Logs: `logs/random/` (`reference_all.txt` is the concatenation of the two references, and `solver3_val.txt`).
With tree symmetry, row symmetry and row memo all switched off (`--notreesym --norowsym --norowmemo`), `solver3` agreed
with the reference on the 607 medium instances it finished before I stopped it to free cores. There
were 0 disagreements. (`logs/random/solver3nosym_medium_partial.txt`)

The superseded version agrees too: `solver2` (no Pareto bound, no memo) gave 0 disagreements on
the 2 706 small instances with and without symmetry, and on the 1 198 medium ones. Without symmetry it
was stopped after 609 of the 1 198, again with 0 disagreements.

### Controls (`data/controls_k26_k27.txt`)

Both control sets have L = 5040 and the same type structure.

| Control | Result | A0 leaves | row nodes | time |
|---|---|---|---|---|
| k=26 (max 70), full set | COVERS, witness rebuilt and checked over Z/5040 (`verified=yes`) | 752 983 (stops at first covering) | 131 969 | 19.9 s |
| k=27 (max 72), full set | COVERS, `verified=yes` | 41 514 315 (stops at first covering) | 713 736 | 46.4 s |
| k=26 minus one modulus, all 26 choices | all 26 NOCOVER (complete search) | 53 680 … 1 092 752 | 0 … 406 338 | 0.9–20 s each |
| k=27 minus one modulus, all 27 choices | all 27 NOCOVER (complete search) | 1 736 336 … 57 972 992 | 0 … 1 673 340 | 20–68 s each |

The witness `solver3` found for k=26 is in `logs/controls/full_k26.txt`. It is not the one in the data
file. Per-instance lines are in `logs/controls/` and `logs/controls_b/` (a second worker queue that ran
the tail of the list in reverse order). Summary: `logs/controls_summary.txt`. The ~18 s floor is the one-off computation of the Pareto set.
Since every single deletion fails to cover, no proper subset covers either: covering is preserved
by supersets. So my search confirms that both controls are irreducible. Together with (A) this shows that the search proves "no covering" for sets of exactly this structure
whose answer is known. It also shows that it finds coverings when they exist, even coverings of the
largest known sizes.

### Deliberately broken variants (flag `--break=N`)

Each variant introduces one bug on purpose:

| Variant | Bug | k=26 control | k=27 control |
|---|---|---|---|
| `--break=1` | allowance / Pareto capacities reduced by 1 (over-pruning) | COVERS (bug not triggered) | COVERS (bug not triggered) |
| `--break=2` | forbidden classes never restored on backtrack | **NOCOVER (wrong)** | **NOCOVER (wrong)** |
| `--break=3` | tree symmetry also drops touched children (only child 0) | **NOCOVER (wrong)** | **NOCOVER (wrong)** |
| `--break=4` | column oracle demands q+1 disjoint groups | **NOCOVER (wrong)** | **NOCOVER (wrong)** |
| `--break=5` | ĉ = ĉ0 = 0 (no commits allowed) | **NOCOVER (wrong)** | **NOCOVER (wrong)** |
| `--break=6` | column oracle accepts q−1 groups (under-pruning) | no result: stopped after about 8 min (run on three deletions) | — |

Four of the five over-pruning variants give the wrong answer on both controls, so the controls detect
broken pruning. Variant 6 was meant to show that a false "covers" is caught by the final check over
Z/5040. It did not finish in the time I had. The flag also makes ĉ and the Pareto set be computed for 6 column
groups instead of 7, with larger blocks and more class choices. I did not find out where the time went,
and I stopped it. The
final check is still exercised: all 333 COVERS lines on random instances and both control coverings
passed it. Variant 1 happens to be harmless on these two instances, and I report it as such. It is
not a claim that the bound is tight.

## 3. Earlier attempts (for the record)

* `solver.cpp` (v1): A0 first, then a plain first-uncovered-point search for the N-problem. Correct, but
  the first N-problem (|C0| = 84) did not finish 2·10^5 nodes in 20 s. Abandoned.
* `solver2b.cpp`: the method above without the Pareto bound and the row memo. It found both control
  coverings, proved all 26 k=26 deletions and 5 of the k=27 deletions non-covering, and proved
  W∖{2,3,4} non-covering in 163 s. It was too slow for the other sets (stopped after about 15 min).
  `solver3` replaces it, and all results in this report come from `solver3`.
* A plain SAT encoding (`sat_encode.py`: one variable per (modulus, residue), a sequential-counter
  at-most-one, one clause per point of Z/5040, the residue of 80 fixed to 0) fed to cadical. It solved the
  k=26 control as SAT in under 5 minutes, but proved nothing UNSAT in 14 minutes (k26 minus 4, W∖{2,4,6},
  W∖{2,3,4}). Stopped; not used for any verdict.

## 4. Claim (A): results

`solver3`, one process per set, run on the compute server under `nice -n 19 taskset -c 0-7`. "A0 leaves"
are the enumerated A0 assignments, "C0" the distinct uncovered sets, "root-pruned" the C0 refuted by the
root bounds, "row nodes" the nodes of the row search, and "oracle" the oracle calls.

| Set | \|A0\| | A0 leaves | C0 solved | root-pruned | row nodes | oracle calls | cover-search nodes | time | result |
|---|---|---|---|---|---|---|---|---|---|
| W∖{2,4,6} | 10 | 86 666 272 | 2 025 552 | 2 019 682 | 9 624 799 | 4 262 986 | 5 483 250 | 84.1 s | no covering |
| W∖{2,3,4} | 10 | 173 332 544 | 12 887 563 | 12 887 563 | 0 | 0 | 0 | 161.5 s | no covering |
| W∖{2,3,5} | 11 | 681 942 400 | 9 568 990 | 9 567 983 | 1 615 525 | 854 941 | 2 176 389 | 410.0 s | no covering |
| W∖{2,3,6} | 10 | 114 041 600 | 4 760 985 | 4 759 825 | 1 298 901 | 450 388 | 729 081 | 98.0 s | no covering |
| W∖{2,3,8} | 10 | 107 919 040 | 3 521 610 | 3 518 812 | 4 650 919 | 1 925 820 | 3 682 234 | 96.3 s | no covering |
| W∖{2,3,10} | 11 | 681 942 400 | 9 568 990 | 9 565 582 | 5 976 273 | 3 248 331 | 4 624 191 | 417.6 s | no covering |

For every set, ĉ = 20, ĉ0 = 2, e = 2, and the Pareto set is {(6,6,2,2,2), (8,8,0,0,0), (12,2,2,2,2),
(20,0,0,0,0)}. The C0 cache holds at most 10^7 entries and is cleared when full. For W∖{2,3,4} it was
cleared once, so some C0 were solved twice. "C0 solved" therefore counts solves, not distinct sets.
Whether a set is covering does not depend on the cache.

**Cross-check without row symmetry and row memo** (`--norowsym --norowmemo`, same binary,
`logs/six/six3nr_i.txt`): all six sets again give NOCOVER. The A0 leaf and C0 counts are identical, as
they must be. The row search is larger, as expected:

| Set | row nodes (sym + memo) | row nodes (neither) | time |
|---|---|---|---|
| W∖{2,4,6} | 9 624 799 | 13 135 274 | 88.6 s |
| W∖{2,3,4} | 0 | 0 | 163.5 s |
| W∖{2,3,5} | 1 615 525 | 3 720 629 | 412.7 s |
| W∖{2,3,6} | 1 298 901 | 1 687 417 | 112.9 s |
| W∖{2,3,8} | 4 650 919 | 6 907 098 | 97.9 s |
| W∖{2,3,10} | 5 976 273 | 14 364 459 | 434.4 s |

The tree symmetry (Lemma C) cannot be switched off for these sets: it would mean about 2·10^12–1.8·10^13
A0 leaves. It is validated on the 3 888 random instances (and without it on the 607 medium ones), by
the controls, and by broken variant 3.

Each set has |A0| = 10 or 11, 9 row moduli (8 for z = 5 and z = 10) and 9 column moduli. The set and
command are in `logs/six/six3_i.txt` (stdout) and `six3_i.err` (progress). Index i follows the order
W∖{2,4,6}, W∖{2,3,4}, W∖{2,3,5}, W∖{2,3,6}, W∖{2,3,8}, W∖{2,3,10}.

## 5. Claim (B)

`code/light_checks.py` (output in `logs/light_checks.txt`):

* all 12 lines have 27 distinct moduli > 1 and reduced residues, and each covers Z over its period, 5040;
* lines 0–1 ⊊ W∖{2,3,20}, lines 2–3 ⊊ W∖{2,3,18}, lines 4–9 ⊊ W∖{2,3,15}, lines 10–11 ⊊ W∖{2,3,9};
* none is a subset of any other of the ten sets.

So each of the four sets properly contains a covering set and is not irreducible. Confirmed.

## 6. Claim (C)

### Lemma 1, re-proved

Let S be a covering set, L = lcm(S), p^e ∥ L with e ≥ 1, S_p = {n ∈ S : p^e | n}, |S_p| < p. Put
L' = L/p. Every n ∈ S∖S_p has v_p(n) ≤ e−1, so n | L'. Fix covering residues and any x ∈ Z. Consider its
p lifts x + tL', t = 0..p−1.

* A modulus n ∈ S∖S_p covers either all of the lifts or none of them, because n | L'.
* A modulus n ∈ S_p covers at most one lift. Mod p^e we have tL' ≡ t·p^{e−1}·u with p ∤ u, and these
  values are distinct mod p^e for t = 0..p−1. So at most one lift is ≡ a_n (mod p^e).

Since |S_p| < p, some lift is covered by no element of S_p, so it is covered by some n ∈ S∖S_p, and that n
covers x. So the residues restricted to S∖S_p cover Z, and S∖S_p is a covering set. (If S∖S_p were
empty this would be impossible, so then S is not covering.) S_p ≠ ∅ because p^e ∥ L, so S∖S_p is a
proper subset. Consequence: if S is irreducible, then |S_p| ≥ p for every p^e ∥ lcm(S). ∎

### Lemma 2, re-proved

Let S be irreducible with max S = y, so S ⊆ T_0 = {2..y}. Suppose S ⊆ T, and a deletion step removes
D = {n ∈ T : p^e | n} where p^e ∥ lcm(T) and |D| < p. If S contained some n with p^e | n, then
v_p(lcm S) = e, because lcm S | lcm T. Also S_p ⊆ D, so |S_p| < p, and Lemma 1 contradicts
irreducibility. So S ∩ D = ∅ and S ⊆ T∖D. By induction S ⊆ W(y), and in particular y ∈ W(y). This holds
for any order of deletions. ∎

### Recomputation

* W(y) for 2 ≤ y ≤ 83: `logs/light_checks.txt`. y ∈ W(y) and |W(y)| ≥ 28 only for y = 63 (|W| = 28),
  70 (29), 72 (30) and 80 (31). W(80) is exactly the 31 divisors of 5040 in [2, 80]. For y = 81, 82, 83,
  y ∉ W(y). (For instance W(64) = W(63), since 64 is deleted because 2^6 ∥ lcm and only one element is
  divisible by 64.)
* Coverings file: 129 lines. 128 are valid covering systems with distinct moduli > 1 and residues in
  [0, m). Line 70 (`… 45:47 … 60:62 …`) has two residues that are not reduced. Reduced (47 mod 45 = 2,
  62 mod 60 = 2), it still covers Z/360. I left it out of the filtering. 110 distinct moduli sets, sizes
  5–27.
* Enumeration (28-subsets of W(y) containing y). Lemma 1 is checked against lcm(S) itself. "Properly
  contains" means a proper subset that is one of the verified coverings.

| y | subsets | violate Lemma 1 | properly contain a covering | survivors |
|---|---|---|---|---|
| 63 | 1 | 0 | 1 | 0 |
| 70 | 28 | 2 | 26 | 0 |
| 72 | 406 | 54 | 352 | 0 |
| 80 | 4 060 | 112 | 3 938 | 10 |

The ten survivors at y = 80 are exactly the ten listed sets. Confirmed. Adding back line 70 could only
remove more sets, and it is not a subset of any of the ten, since it contains 3, 4 and 6. So the result
does not depend on it.

### Logic of (C) and (D)

* The definitions in claims.md (covering set: all moduli > 1, residues exist; irreducible: covering and
  no proper subset is covering, with fresh residues) are the ones used in Lemmas 1–2 and in the filters.
  I did not check them against the Lean file; I was not allowed to read anything beyond claims.md and the
  data.
* "Violates Lemma 1" is applied correctly. If S is not covering, it is not irreducible. If it is covering,
  S∖S_p is a proper covering subset.
* "Properly contains a covering set" is applied correctly, with strict inclusion and only after each
  covering is verified.
* Every S with |S| = 28 and max S ≤ 83 has 29 ≤ y = max S ≤ 83. Lemma 2 puts S inside W(y), so the
  enumeration over y ≤ 83 with y ∈ W(y) is exhaustive.
* (D): the ten survivors are not irreducible, six by (A) (not covering sets) and four by (B), so no
  irreducible 28-set with max ≤ 83 exists, and m(28) ≥ 84 follows given (A).

## 7. Flaws found

1. `data/coverings_k28_y80.txt`, line 70: residues 47 (mod 45) and 62 (mod 60) are not reduced. The system
   is still a covering, and it does not affect (C).
2. No mathematical gap found in (C) or (D). Lemma 1 is stated for covering sets. The filter "violates
   Lemma 1" is still correct for non-covering S, because such S are not irreducible anyway. The claims
   do not say in which order W(y) deletes elements, but Lemma 2 holds for any order (proof above).
3. Limits of this review (not flaws in the claims):
   * (A) rests on one search program of my own (`solver3`). It is checked against two simpler
     independent references on 3 888 random instances, on 2 + 53 controls, with the row
     symmetry/memo switched off, and with broken variants. A plain SAT run did not finish. There is no
     DRAT-style certificate.
   * The C0 cache is cleared when it reaches 10^7 entries. This only repeats work.
   * The tree-symmetry reduction cannot be switched off for the target sets. Its correctness rests on
     Lemma C and on the random and control tests.

## 8. Files

* `code/solver3.cpp`: the search used for every verdict in (A) and for the controls.
* `code/brute.cpp`, `code/ref_dfs.cpp`: the references; `code/gen_random.py`, `code/compare.py`.
* `code/light_checks.py`: (B), (C), W(y).
* `code/solver.cpp`, `code/solver2b.cpp`, `code/sat_encode.py`: superseded attempts.
* `code/run_*.sh`: the run scripts used on the compute server.
* `logs/`: all outputs.

OVERALL: NO REFUTATION FOUND
