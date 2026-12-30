# Program 1 for Erdős problem 32: does any set of 16 shifts cover [2, 1272]?

For k ≥ 1, M(k) is the largest N such that some set A of at most k non-negative integers satisfies [2, N] ⊆ P + A (P the primes). This folder contains an exact, complete search that decides, for given N and k, whether such an A exists, and prints one if it does. The target is k = 16, N = 1272: since {0, 1, 5, 7, 8, 14, 16, 17, 21, 25, 45, 60, 144, 206, 208, 279} covers [2, 1271], a "none" answer at N = 1272 gives M(16) = 1271.

## Files

| File | What it is |
|---|---|
| `cover32.cpp` | the search (C++17, threads, integer arithmetic only) |
| `run.sh` | builds, runs the controls, then the target; `THREADS` (default 8) sets the threads |
| `check_witness.py` | independent checker: reads N and a set of shifts and verifies [2, N] ⊆ P + A from the definition (trial division) |
| `brute.py` | brute force from the definition (all sets of at most k shifts in [0, N − 2]) used by the controls |
| `controls.py` | the controls listed below, each with its expected result |
| `MEASURE.md` | measured times for k = 13, 14, 15 and the estimate for k = 16 at N = 1272 |

## How to run

```
THREADS=28 ./run.sh                 # controls, then the target k = 16, N = 1272
SKIP_CONTROLS=1 THREADS=28 ./run.sh # target only (controls already passed)
./cover32 959 15 --threads 2 --split 8 --done k15.done --stats
python3 check_witness.py 1271 0,1,5,7,8,14,16,17,21,25,45,60,144,206,208,279 16
```

`run.sh` writes everything under `out/`. The target is split into pieces (the subtrees below depth `SPLIT`, default 8: 79,762 pieces for k = 16, N = 1272). Each finished piece is appended to `out/target_16_1272.done` as `piece <id> nodes <n> sec <t> NONE|FOUND <shifts>`. Stopping and rerunning `run.sh` resumes: finished pieces are skipped, and the file header (N, k, split and every search option) must match or the program refuses to continue. The run ends with `RESULT NONE` (no cover; total nodes and time), `RESULT FOUND N= k= shifts=…` (the cover is then checked by `check_witness.py` and the search continues at the first N it does not reach), or `RESULT INCOMPLETE` (rerun to resume). Controls passed once are not rerun (`out/controls.ok`).

Program output: `RESULT NONE N= k= nodes= time=`, or `RESULT FOUND … shifts=…`. `--stats` adds, per depth, the nodes visited and how many were cut by each rule.

## Method

**State.** A node of the search is a triple (U, r, L): U ⊆ [2, N] the integers not yet covered, r the number of shifts still allowed, L ⊆ [0, N − 2] the shifts still allowed. A state is *solvable* if some S ⊆ L with |S| ≤ r covers U, i.e. U ⊆ ⋃_{a∈S} C(a) with C(a) = (a + P) ∩ [2, N]. The root is ([2, N], k, [0, N − 2]); shifts larger than N − 2 cover nothing in [2, N], so the root is solvable exactly when M(k) ≥ N.

**Representation.** Integers are stored by residue mod 6: six bitsets, one per class t, bit j standing for 6j + t (4 words per class for N ≤ 1535). For each shift a the program precomputes two bitsets: the a + p with p ≥ 5 prime, p ≡ 1 (mod 6) (all in class a + 1), and with p ≡ 5 (mod 6) (all in class a − 1), plus the two single elements a + 2 and a + 3. The primes come from a sieve of Eratosthenes.

**Branching.** n₀ = min U. Some shift of every solution covers n₀, i.e. is n₀ − p for a prime p ≤ n₀. The candidates a ∈ L with n₀ − a prime are ordered (by their gain |C(a) ∩ U|, largest first; ties by list order) as a₁, …, a_m, and child i is (U \ C(aᵢ), r − 1, L \ {a₁, …, aᵢ}): it takes aᵢ and forbids a₁, …, a_{i−1}. With r = 1 the node simply tests every candidate a for U ⊆ C(a).

**At each node with r ≥ 2**, in this order:
1. gains of the shifts of L, exact or partly bounded (rule L), dropping shifts that cover nothing in U (rule Z);
2. the parity and mod-6 bound (rule B); if it fails the node is cut;
3. exclusion of shifts by gain thresholds (rule E), repeated up to 3 rounds;
4. for r ≤ 6: the largest union of two shifts of the same parity (lemma 5), tightening rule B and rule E, and for r ≤ 5 pair exclusion (rule E2);
5. branching on n₀; before entering a child, rule C is tried with the parent's numbers.

**Pieces.** Every thread runs the same deterministic search down to depth `split`; the nodes reached at that depth are numbered in search order, and each thread takes the next unclaimed number from a shared counter and searches only that subtree. Earlier siblings are forbidden in every thread whether or not that thread searched them, so the pieces are exactly the subtrees of the single-threaded search.

## Lemmas and proofs

Notation at a node (U, r, L), for a ∈ L:
- g₁(a) = #{u ∈ U : u − a is a prime ≥ 5, ≡ 1 (mod 6)}, g₂(a) the same with ≡ 5 (mod 6), b₂(a) = [a + 2 ∈ U], b₃(a) = [a + 3 ∈ U];
- x(a) = g₁(a) + g₂(a) + b₃(a), and X(a) the set of those elements (the "cross" part);
- U_t = {u ∈ U : u ≡ t (mod 6)}, U_odd, U_even;
- T_E(m), T_O(m): sum of the m largest x(a) over even, odd a ∈ L (all of them if fewer than m);
- K1_c(m), K2_c(m): sum of the m largest g₁(a), g₂(a) over a ∈ L with a ≡ c (mod 6);
- S2_c, S3_c: number of a ∈ L, a ≡ c (mod 6), with b₂(a) = 1, b₃(a) = 1; σ_odd = S2₁ + S2₃ + S2₅, σ_even = S2₀ + S2₂ + S2₄.

**Lemma 1 (where a shift can reach).** For u ∈ C(a), u − a is 2, 3, or a prime p ≥ 5, and then p ≡ ±1 (mod 6). Hence |C(a) ∩ U| = g₁ + g₂ + b₂ + b₃, the four parts being disjoint; the g₁ part lies in class a + 1, the g₂ part in class a − 1, a + 2 in class a + 2, a + 3 in class a + 3, and a shift never reaches classes a and a + 4. The elements of X(a) have the parity opposite to a (odd prime), and a + 2 has the parity of a.

*Proof.* Every prime other than 2 and 3 is ≡ 1 or 5 (mod 6); the four cases give different values of u − a, so the parts are disjoint, and u ≡ a + (u − a) (mod 6). Parity: u − a odd exactly when u − a ≠ 2. ∎

**Lemma 2 (monotonicity).** If U′ ⊆ U and L′ ⊆ L, then g₁, g₂, b₂, b₃, x computed at U′ are at most their values at U, and T, K1, K2, S2, S3 and the pair maximum P (lemma 5) computed over L′ at U′ are at most those over L at U.

*Proof.* Each is the size of a subset of U, or a count or a sum of the largest values over a set of shifts; all are monotone in U and in L. ∎

**Lemma 3 (parity).** If S ⊆ L with |S| ≤ r covers U, then for e = number of even shifts of S and o = r − e:
(P1) |U_odd| ≤ T_E(e) + min(o, σ_odd), (P2) |U_even| ≤ T_O(o) + min(e, σ_even).

*Proof.* Let o′ ≤ o be the number of odd shifts in S. By lemma 1, an odd u ∈ U is covered either by an even shift a through an odd prime (u ∈ X(a)) or by an odd shift a with u = a + 2. So |U_odd| ≤ Σ_{a∈S even} x(a) + #{a ∈ S odd : b₂(a) = 1} ≤ T_E(e) + min(o′, σ_odd) ≤ T_E(e) + min(o, σ_odd). (P2) is the same with the parities exchanged. ∎

**Lemma 4 (mod 6).** If S ⊆ L covers U and has n_c shifts in class c, then for every class t,
|U_t| ≤ K1_{t−1}(n_{t−1}) + K2_{t+1}(n_{t+1}) + min(n_{t−3}, S3_{t−3}) + min(n_{t−2}, S2_{t−2}).
For the odd classes t this gives, with D_t = max(0, |U_t| − K1_{t−1}(n_{t−1}) − K2_{t+1}(n_{t+1}) − min(n_{t−3}, S3_{t−3})), which depends only on the even counts (n₀, n₂, n₄):
(a) D_t ≤ S2_{t−2} for t = 1, 3, 5, and (b) D₁ + D₃ + D₅ ≤ n₁ + n₃ + n₅ = number of odd shifts of S.
Let β_odd(e) be the least D₁ + D₃ + D₅ over the triples (n₀, n₂, n₄) with sum e that satisfy (a) (∞ if none), and β_even(o) the same with the classes shifted by one. Then (M) β_odd(e) ≤ o and β_even(o) ≤ e for e, o as in lemma 3.

*Proof.* By lemma 1, an element of U_t is covered by a shift of class t − 1 (through p ≡ 1, counted by g₁), of class t + 1 (p ≡ 5, g₂), of class t − 3 (as a + 3) or of class t − 2 (as a + 2). Summing over the shifts of S by class, the first two kinds are at most the sums of the n_{t∓1} largest values, and each shift of class t − 3 or t − 2 adds at most one element and only if its b₃ or b₂ is 1. For odd t the classes t ± 1, t − 3 are even and t − 2 is odd, so D_t ≤ min(n_{t−2}, S2_{t−2}), which gives (a) and, summing over t = 1, 3, 5 (the classes t − 2 are 5, 1, 3), (b). Adding a shift to a class never increases any D_t, so β_odd is non-increasing; with e′ the actual number of even shifts of S and o = r − e′ ≥ o′: β_odd(e′) ≤ o′ ≤ o, and β_even(o) ≤ β_even(o′) ≤ e′. ∎

**Lemma 5 (pairs).** Let P_E be the largest |X(a) ∪ X(b)| over two distinct even shifts a, b ∈ L, and T′_E(m) = min over 0 ≤ j ≤ m/2 of (j·P_E + T_E(m − 2j)). Then the cross coverage |⋃ X(a)| of any m even shifts of L is at most T′_E(m). The same holds for odd shifts with P_O, T′_O. Any number ≥ P_E may be used in place of P_E.

*Proof.* Split the m shifts into j pairs and m − 2j single shifts. The union is at most the sum of the pair unions (each ≤ P_E) and of the single x values (at most the m − 2j largest). Taking the best j gives T′_E(m); a larger value than P_E only weakens the bound. ∎

The program computes P_E exactly by scanning pairs in decreasing order of x(a) + x(b) and stopping when that sum falls below the best union found. It first computes the critical value c (the smallest P_E for which rule B could still hold, with T_O untightened); it only looks for pairs reaching c, and if none does, it uses c − 1, which is ≥ P_E.

### Rules

**Rule Z (useless shifts).** A shift with C(a) ∩ U = ∅ is removed from L. If S solves the state, S \ {a} does too.

**Rule B (node bound).** If no e ∈ {0, …, r} satisfies (P1), (P2) (with T′ in place of T when pairs are computed) and, when r ≤ 12, (M), the state is not solvable. *Proof:* lemmas 3, 4 and 5 hold together for the same e, the number of even shifts of a solution.

**Rule E (exclusion by gain).** Call e ∈ {1, …, r} admissible for even shifts if (P2) and (M) hold for e. Let θ_E be the least value of |U_odd| − T′_E(e − 1) − min(r − e, σ_odd) over admissible e (∞ if none). Every even a ∈ L with x(a) < θ_E is in no solution S ⊆ L with |S| ≤ r, and is removed; odd shifts likewise with θ_O. *Proof:* if a ∈ S and S has e ≥ 1 even shifts, then by the argument of lemma 3, |U_odd| ≤ x(a) + (cross coverage of the other e − 1 even shifts) + min(r − e, σ_odd) ≤ x(a) + T′_E(e − 1) + min(r − e, σ_odd) (T′ over all of L, a included, is still an upper bound), and e is admissible by lemmas 3 and 4. ∎

**Rule E2 (exclusion by pairs, r ≤ 5).** An even a ∈ L that passes rule E is still removed unless, for some admissible e with x(a) ≥ |U_odd| − T′_E(e − 1) − min(r − e, σ_odd): e = 1, or some even b ≠ a in L has |X(a) ∪ X(b)| ≥ |U_odd| − T′_E(e − 2) − min(r − e, σ_odd). *Proof:* if a ∈ S with e ≥ 2 even shifts, S has another even shift b, and the cross coverage of S's even shifts is at most |X(a) ∪ X(b)| + T′_E(e − 2). ∎

**Rule C (cutting a child from the parent).** The child for a has U′ = U \ C(a), r − 1 and L′ ⊆ L. Its class counts |U′_t| = |U_t| − |C(a) ∩ U_t| are known exactly from the parent's gains, and by lemma 2 the parent's T′, K1, K2, S2, S3 bound the child's from above. Rule B evaluated with these numbers is a weaker form of rule B for the child; if it fails, the child is not solvable and is not visited.

**Rule L (partial evaluation of gains).** A node does not always compute the gains of all of L. The parent's list is kept sorted by the parent's x(a), separately for each parity. The node computes exact gains in that order, in batches (8, 16, 32, …). The shifts not yet computed of parity q have, at this node, x, g₁ and g₂ at most v_q, the parent's x of the first of them (lemma 2 and the order); their b₂ and b₃ are at most 1. The program replaces them by min(r, count) copies of v_q in every T and K list of their parity and adds their count to S2 and S3 of every residue class of their parity (each of them could hit any such class at most once). All quantities then bound the true ones from above and every condition of rule B is monotone in them, so (i) if rule B fails, the node is not solvable; (ii) the thresholds computed this way are at most the true θ (larger T and more admissible e), so rule E with them is valid, and when v_q < θ_q every remaining shift of parity q is removed without computing its gains. The node continues until both parities are either fully computed or removed this way.

**Rule R (last shift).** With r = 1 the state is solvable exactly when one shift a ∈ L with n₀ − a prime satisfies U ⊆ C(a); the program tests all of them.

### Completeness

*Claim:* if the root is solvable, the program reports a cover. Induction on r along the search: suppose a node is solvable. Rules Z, E, E2 and L only remove shifts that no solution within the current list uses (or that a solution can drop), so the node stays solvable; rules B, C, L(i) only cut unsolvable states. Let S be a solution and aᵢ the first candidate (in the order used) that belongs to S; such a candidate exists because some shift of S covers n₀ and S ⊆ L. Since a₁, …, a_{i−1} ∉ S, the set S \ {aᵢ} lies in L \ {a₁, …, aᵢ}, has at most r − 1 shifts and covers U \ C(aᵢ): child i is solvable. With r = 1, rule R is exact, and U = ∅ is reported as a cover. The depth is at most k, so a cover is reached.

*Soundness of a reported cover:* U is updated exactly (U \ C(a)), so the chosen shifts cover [2, N]; `run.sh` and the controls check every reported cover again with `check_witness.py`.

*Pieces:* the pieces are the subtrees of the depth-`split` nodes of the same deterministic search, so "every piece NONE and no cover above depth `split`" is exactly "the whole search NONE". A piece is recorded only when its subtree has been searched completely (pieces interrupted after another piece finds a cover are not recorded).

## Controls (`controls.py`, run by `run.sh` before the target)

Each prints PASS or FAIL; `run.sh` does not start the target unless all pass.

1. **Checker.** Accepts every published witness for k = 1…15 at M(k) and the 16-shift witness at 1271; rejects each of them at M(k) + 1, with any one shift removed, and with the last shift changed (+1).
2. **Brute force from the definition** (`brute.py`, all sets of at most k shifts in [0, N − 2]): for k ≤ 4 and every 2 ≤ N ≤ M(k) + 3, and for k = 5 at N = 37…42, the main program gives the same answer, and every cover it reports is checked.
3. **Deliberately broken rule.** `--broken` drops the single-element terms min(o, σ_odd), min(e, σ_even) from lemma 3 (an unsound rule); the control expects some k ≤ 9 where the program then fails to reproduce M(k). It fails for k = 2, 3, 4, 5, 7, 8, 9.
4. **Ablations.** Seven variants (no pair exclusion, no pairs, no mod 6, no rule C, no rule L, no exclusion at all, other child order with one exclusion round) must reproduce M(k) for k ≤ 11.
5. **Path of a known cover** (`--follow`): the search restricted, at every node, to the first candidate that belongs to a given cover (all other rules active). It must end with a cover. Run for the published witnesses k = 1…15, the 16-shift covers of [2, 1270] and [2, 1271], and 20 random sets. A rule that wrongly cut or removed anything on these paths would make this fail.
6. **Planted covers.** Random sets of 6–13 shifts built from 0 by repeatedly covering the smallest uncovered number with a random prime; the largest N they cover is computed, and the free search (`--split 6`) must find a cover there with the same k. The same generator gives the 20 random sets of control 5 (k = 6…16).
7. **M(k) for k ≤ 15** (default; `CONTROL_KMAX`): a cover of [2, M(k)] found and checked, and no cover of [2, M(k) + 1].
8. **Must succeed at k = 16**: a cover of [2, 1210] and of [2, 1270] by the free search (`MUST_SUCCEED`, default `1210,1270`; add 1271 to try the strongest form).

## Measured times

See `MEASURE.md`. The log of the last full control run (2 threads, k ≤ 13, must-succeed 1210) is `logs/controls.log`: 396 PASS, no FAIL.

## Diagnostic options

`--sample S O` searches only the pieces with id ≡ O (mod S) and prints their nodes and time (used for the k = 16 estimate). `--locate a1,…,ak` prints the id of the piece that holds the canonical path of a given cover. `--follow a1,…,ak` is control 5. `--stats` prints, per depth, nodes, cuts and evaluated gains. None of them changes the search.
