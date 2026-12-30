# μ(N) for Erdős problem 1200: program 2

For N ≥ 2, μ(N) is the least value of Σ_{p∈P} 1/p over sets P of primes p ≤ N that admit one residue a_p (mod p) for each p ∈ P with every integer 1 ≤ n ≤ N in at least one class (μ(N) = ∞ if no such P exists). This is the finite form of `erdos_1200` in Formal Conjectures with x = N + 1.

`mu1200.cpp` computes μ(N) exactly for one N per call, together with an optimal set P and its residues. `driver.py` runs a range of N, one record per N, and can be stopped and resumed. `check_witness.py` re-checks every witness with exact rational arithmetic. `controls.py` runs the controls. `run.sh` does all of it.

## Notation

- 𝒫 = primes ≤ N, 𝒮 = small primes (2p ≤ N), ℒ = large primes (2p > N).
- M = ∏_{p∈𝒫} p and w(P) = Σ_{p∈P} M/p, an integer, so Σ_{p∈P} 1/p = w(P)/M. Every comparison of sums is a comparison of these integers (192-bit unsigned arithmetic, M < 2^155 for N ≤ 126; GMP converts to fractions for output). No floating point is used anywhere.
- C(p, a) = {n ∈ [1, N] : n ≡ a (mod p)}.
- For X ⊆ [1, N], λ(X) = min { w(L) : L ⊆ ℒ and residues for L whose classes contain X } (λ(∅) = 0, λ(X) = ∞ if impossible).

## Method

### Outer level: sets of small primes

For every S ⊆ 𝒮 the program decides, by one exhaustive search, whether some covering P with P ∩ 𝒮 ⊆ S has w(S) + w(P ∩ ℒ) < U, where U is the current upper bound (the cost of the best covering found so far). Lemma 4 below shows that this is the same as asking whether some choice of residues for the primes of S leaves an uncovered set X with λ(X) < U − w(S). So each search handles at once every set P = S ∪ L with L ⊆ ℒ; the large primes are never enumerated, they are chosen optimally by a matching argument (Lemma 3).

The sets S are visited through the tree of excluded sets E = 𝒮 ∖ S: the root is E = ∅, and the children of E are E ∪ {q} for every q after the last element of E (primes ordered by size). Every subset of 𝒮 is a node exactly once. At a node:

1. If Σ_{p∈S} ⌈N/p⌉ + 2|ℒ| < N, no P ⊆ S ∪ ℒ covers [1, N] (counting), and neither does any subset: the subtree is pruned.
2. If some superset S ∪ {q} (q ∈ E) is already known to be refuted (see 4), S is refuted too (Lemma 1): the subtree is pruned.
3. A lower bound b(S) for w(P) over coverings with P ∩ 𝒮 = S is formed: w(S), raised by bounds proved earlier in the same run or proved for N − 1 (reuse, below). If b(S) ≥ U, S is not searched, but its children are visited (they have smaller w).
4. Otherwise S is searched. If the search was unrestricted (U − w(S) > w(ℒ) during the whole search, so the cost bound never limited the large primes) and found no covering, then S ∪ ℒ admits no covering: S is marked refuted and its subtree is pruned (Lemma 1). Otherwise S gets the proved bound b(S) = max(U at the end of the search, b(S)) and its children are visited.

### Inner search for one S

A node of the search is (R, X, T, A): T ⊆ S are the primes without a residue yet, A_p ⊆ ℤ/p the residues still allowed for p ∈ T, X the integers committed to the large primes, R the integers not yet covered and not in X. The node stands for all completions (a residue in A_p, or "unused", for every p ∈ T) and its value is λ(X ∪ (R ∖ ∪_{p∈T} C(p, a_p))). With β = U − w(S), the search must find a completion of value < β if there is one (and then U drops, so β drops). The rules, each proved in "Completeness" below:

- (R0) Residues covering nothing of R are removed; a prime with none left is dropped.
- (R1) Capacity. Let best_p = max_{a∈A_p} |C(p, a) ∩ R|, k = the largest k with (sum of the k cheapest large weights) < β, and m = the size of a maximum matching between Y ∩ [1, N − p_min] and Y ∩ [p_min + 1, N] with edges {x, x + p}, p ∈ ℒ, where Y = R ∪ X and p_min = min ℒ (capped by k and by the number of primes p with such an edge). If Σ_{p∈T} best_p + k + m < |R| + |X|, the node has no solution.
- (R2) With slack s = Σ best_p + k + m − |R| − |X|, a residue a with |C(p, a) ∩ R| < best_p − s is removed from A_p.
- (R3) A prime with one allowed residue gets it.
- (R4) An integer of R covered by no allowed (p, a) moves to X; the node dies if λ(X) ≥ β.
- (R5) If |X| + 1 > k, an integer n of R covered by exactly one allowed (p, a) with λ(X ∪ {n}) ≥ β forces a_p = a.
- (R6) Branching. Let v be the least number of primes that can still cover an integer of R. If some prime has at most v + 1 allowed residues, branch on its residues (no "unused" child). Otherwise take the least integer n of R with v options and branch: "n covered by p_1", "n not covered by p_1, covered by p_2", …, and finally "n covered by no small prime" (n moves to X).
- (R7) Leaf: R = ∅; the completion has value λ(X); if it is < β, the covering is assembled (small residues plus the optimal large assignment from Lemma 3), checked, stripped of redundant classes, and offered as the new U.
- Symmetry at the root: if 2 ∈ S, a_2 = 1 (Lemma 5). Then the smallest remaining prime p_0 only takes residues a with a ≤ (c − a) mod p_0, where c = N + 1 if 2 ∉ S and c = 2⌊N/2⌋ + 2 if 2 ∈ S (Lemma 6); if the chosen a is its own mirror, the same restriction is applied to the next prime, and so on.

λ(X) is computed exactly by enumerating, for the least element x of X, either a partner x + p ∈ X with p ∈ ℒ unused, or "x alone", with the cheapest unused large primes charged to the lone elements at the end, and a lower-bound cut; results are cached per X.

### Upper bound U

Every value of U is the exact cost of a covering the program built and checked:

- the optimal covering of N − 1 (when given with `--seed`), as is, shifted by +1 (a covering of [0, N − 1] shifted is a covering of [1, N]), or with one more prime added to cover the one integer it misses;
- short searches (200 000 nodes each) on a few likely S: the seed's S, 𝒮 itself, 𝒮 minus {2}, minus {3}, minus {2, q}, then up to three rounds of the best S found minus one more prime (skipped when the seed is an exact covering and N is composite);
- for composite N, "probe" passes: the searches of a candidate list (the seed's S and its neighbours, 𝒮 minus {2, q} and {2, q, r}) are run with an artificial bound c = μ(N − 1) + 0.004, + 0.008, + 0.016 in turn, stopping at the first c below which a covering is found. A probe search that finds nothing proves b(S) ≥ c, which is kept;
- then the full tree with U = best covering, after first running the searches for the seed's S, the best S so far and 𝒮 minus {2, q} (they usually contain the optimum, and they make U small early).

None of this matters for correctness: U only decides how much is pruned.

### Reuse of N − 1 (composite N only)

After each N the program saves, for every S it decided, either "refuted" or the proved bound b(S) (file `state/map_N.txt`). When N is composite, the primes ≤ N and ≤ N − 1 coincide, M is the same, and Lemma 7 shows that every saved fact for N − 1 holds for N. The driver passes the file of N − 1 with `--load-map`; the program checks that it belongs to N − 1 and to the same M. A whole range can be recomputed without reuse with `driver.py --no-reuse --no-seed --no-probe`; the controls do this for 90 ≤ N ≤ 100.

### Parallelism

Threads take tasks (tree nodes and pieces of searches) from a shared stack. When a thread is idle and the stack is empty, a running search hands over the untried branches of its shallowest open branching point as new tasks. A search for S ends when all its pieces end; "found" and "restricted" are the OR of its pieces, so the refutation and bound rules above apply unchanged.

## Completeness

**Lemma 1 (monotonicity in P).** If P covers [1, N] and P ⊆ Q ⊆ 𝒫, then Q covers [1, N].
*Proof.* Keep a_p for p ∈ P, give the other primes any residue. ∎

Consequences used: a refuted S (no P ⊆ S ∪ ℒ covers) has only refuted subsets; a prime left "unused" can always be given a residue without losing a covering.

**Lemma 2 (large primes).** For p ∈ ℒ, C(p, a) has at most two elements, and if two, they are x and x + p with x ≤ N − p. Every n ∈ [1, N] lies in C(p, n mod p).
*Proof.* Two elements of C(p, a) differ by a positive multiple of p, at most N − 1 < 2p. ∎

**Lemma 3 (λ).** λ(X) is the least value, over families F of disjoint pairs {x, x + p} ⊆ X with distinct primes p ∈ ℒ, of Σ_{pairs} M/p plus the sum of the |X ∖ ∪F| smallest weights M/q of primes q ∈ ℒ not used by F (∞ if there are fewer such primes than lone elements).
*Proof.* Such a family gives a covering of X: residue x mod p covers the pair, and any prime covers any single element (Lemma 2). Conversely, take an optimal covering of X by L ⊆ ℒ and assign each element of X to one prime of L covering it; a prime gets at most two elements, and two only as a pair {x, x + p} (Lemma 2); the primes with one element can be replaced by the cheapest primes not used by pairs without raising the cost. ∎
The program's enumeration reaches every family: the least remaining element is either in a pair, whose other element is larger, hence x + p, or alone. The cut "partial cost + (sum of the j cheapest large weights) ≥ best", where j = lone elements so far + ⌈remaining/2⌉, is valid because every completion uses at least j more distinct large primes.

**Lemma 4 (decomposition).** For S ⊆ 𝒮: some covering P with P ∩ 𝒮 = S has w(P) < U if and only if some residues for S leave X = [1, N] ∖ ∪_{p∈S} C(p, a_p) with w(S) + λ(X) < U. Allowing primes of S to stay unused does not change this (Lemma 1).
*Proof.* P = S ∪ L covers iff L covers what S leaves; the best L costs λ(X). ∎

**Lemma 5 (prime 2).** If P ∋ 2 covers [1, N] with a_2 = 0, then b_2 = 1, b_p = a_p + 1 (p ≠ 2) also covers [1, N].
*Proof.* Odd n are covered by b_2. For even n, n − 1 is odd and in [1, N], so n − 1 ≡ a_p for some odd p ∈ P (2 does not cover it), and n ≡ b_p. ∎

**Lemma 6 (reflection).** Let c = N + 1 if 2 ∉ P, and c = 2⌊N/2⌋ + 2 if 2 ∈ P with a_2 = 1. If P covers [1, N], then b_p = (c − a_p) mod p covers [1, N], with b_2 = 1 in the second case.
*Proof.* If 2 ∉ P: n ↦ c − n maps [1, N] onto itself and C(p, a) onto C(p, c − a). If 2 ∈ P: c is even, so b_2 = (c − 1) mod 2 = 1 and odd n are covered; for even n ∈ [1, N], c − n is even and lies in [2, N] (c − n ≥ c − 2⌊N/2⌋ = 2 and c − n ≤ c − 2 ≤ N), so it is covered by some odd p (2 does not cover even numbers), c − n ≡ a_p, and n ≡ b_p. The cost is unchanged, and the large primes are mapped the same way, so λ of the mirrored uncovered set is unchanged. ∎
At the root the set of solutions (after a_2 = 1) is invariant under the reflection, so a solution exists iff one exists with a_{p_0} ≤ (c − a_{p_0}) mod p_0. If a_{p_0} = a is its own mirror, the solutions with a_{p_0} = a form an invariant set again, and the argument repeats for the next prime. These branchings happen before any other rule, on nodes that are exactly invariant.

**Lemma 7 (reuse).** Let N be composite. (a) A covering of [1, N] by P is a covering of [1, N − 1] by the same P, and 𝒫(N) = 𝒫(N − 1). (b) 𝒮(N − 1) ⊆ 𝒮(N), ℒ(N) ⊆ ℒ(N − 1), and 𝒮(N) ∖ 𝒮(N − 1) ⊆ ℒ(N − 1). Hence, if no covering P of [1, N − 1] with P ∩ 𝒮(N − 1) = S has w(P) < b, then no covering P' of [1, N] with P' ∩ 𝒮(N − 1) = S has w(P') < b; and if no P ⊆ S ∪ ℒ(N − 1) covers [1, N − 1], then no P' ⊆ S' ∪ ℒ(N) with S' ∩ 𝒮(N − 1) = S covers [1, N], because S' ∪ ℒ(N) ⊆ S ∪ ℒ(N − 1).
*Proof.* (a) is restriction; N is not prime so no new prime appears. (b) p ≤ (N − 1)/2 implies p ≤ N/2; a prime that becomes small at N satisfies 2p = N, so 2p > N − 1. The rest follows from (a), (b) and Lemma 1. ∎
The program looks up S' ∩ 𝒮(N − 1), which is the bit mask of S' cut to the first |𝒮(N − 1)| primes, since 𝒮(N − 1) is an initial segment of 𝒮(N).

**The search rules are sound.** Fix β and a node. Say a completion is a solution if its value is < β. Each rule keeps at least one solution whenever the node has one, and never changes the value of a completion it keeps:

- (R0): a residue covering nothing of R gives the same value as "unused".
- (R1): in any completion the small primes cover at most Σ best_p elements of R. The large primes must cover the rest of R and all of X; a set L ⊆ ℒ with w(L) < β has |L| ≤ k; choosing for each covered element one prime of L covering it, the primes with two elements form a matching between the two sides (Lemma 2: x ≤ N − p ≤ N − p_min and x + p ≥ p_min + 1, and these two ranges are disjoint since 2p_min > N), with distinct primes; so L covers at most k + m elements of Y.
- (R2): fixing a_p = a gives a child whose bound in (R1) is at most the parent's minus (best_p − |C(p, a) ∩ R|), so it fails when that difference exceeds s. "Unused" counts as 0 and is either excluded the same way or dominated by (R3)/(R6).
- (R3), (R6) without an "unused" child: replacing "unused" by any allowed residue shrinks the uncovered set and λ is monotone, so the value does not grow (Lemma 1).
- (R4): such n stays uncovered by small primes in every completion; λ is monotone, so if λ(X) ≥ β there is no solution below.
- (R5): if a_p ≠ a then n ends in the uncovered set, whose λ is then ≥ λ(X ∪ {n}) ≥ β. When |X| + 1 ≤ k, λ(X ∪ {n}) < β always (singles with the cheapest primes), so the rule is only tried when |X| + 1 > k.
- (R6) on an integer: the children partition the completions by the first prime covering n, or none; "none" means n is uncovered, which is what moving n to X records.
- Symmetry: Lemmas 5 and 6.

So, as long as β stays above the value of some completion, the search reaches a leaf of value at most that value and records it.

**Theorem.** Let U* be the cost of the covering printed at the end (or ∞ if none). No covering of [1, N] costs less than U*. Hence μ(N) = U*/M.
*Proof.* Suppose P covers [1, N] with w(P) < U*. U only decreases, so U ≥ U* > w(P) at all times. Let S = P ∩ 𝒮 and E = 𝒮 ∖ S. An ancestor E' ⊆ E of E in the tree, with S' = 𝒮 ∖ E' ⊇ S, is never pruned: not by capacity (P ⊆ S' ∪ ℒ covers, so the count is at least N); not as refuted, because a refutation (by a search, by a refuted superset, or by Lemma 7) says that no subset of S' ∪ ℒ covers, and P is one. So the node E is visited. It is not skipped: every bound b(S) in use is a proved bound (w(S) trivially; bounds from searches, see below; Lemma 7), so b(S) ≤ w(P) < U. So S is searched with β = U − w(S) > w(P ∩ ℒ) ≥ λ(uncovered by P's residues on S) throughout; by the soundness of the rules the search records a covering of cost ≤ w(P) < U*, so the final U is below U*, a contradiction. ∎

**Bounds and refutations produced by a search are valid.** All pruning in a search of S happened with some β_t ≥ U_end − w(S), where U_end is U when the last piece of the search ended. By the argument of the theorem, any covering P with P ∩ 𝒮 = S and w(P) < U_end would have been recorded, giving U < U_end; so b(S) = U_end is a valid bound. If β_t > w(ℒ) at all times, the cost bound never cut anything (every finite λ is below β), so the search found a covering iff some P ⊆ S ∪ ℒ covers: if it found none, S is refuted. A probe pass with an artificial bound c proves b(S) ≥ c in the same way (that is the case U = c with no covering).

Termination: the tree is finite, every search branches on a finite set of residues and integers and each branch fixes a residue or moves an integer to X.

## Output

`driver.py` appends one JSON record per N to the output file:

- `mu` (reduced fraction), `mu_decimal` (12 decimals, rounded), `P`, `omitted`, `residues` (pairs [p, a]);
- `U0`, `U0_decimal`, `U0_source`: the best covering known before the full tree (`seed`, `seed-shifted`, `seed-extended`, `seed-shifted-extended`, `phase1`); `found_by`: where the printed covering came from (`phase2` means the exhaustive search improved U); `probe_passes`, `last_failed_probe_cap`;
- `sets_checked`: number of searches run (one per set S searched, counting a set again if it is searched in a later pass), `skipped_by_bound`, `skipped_by_reuse`, `refuted`, `refuted_by_reuse`, `refuted_via_superset`, `capacity_pruned`, `outer_nodes`, `inner_nodes` (search nodes), `phase1_searches`, `phase1_nodes`, `donations`;
- `reused_previous`, `threads`, `wall_s`, `cpu_s`, `phase1_wall_s`; `source` (hash of `mu1200.cpp`; on restart, records from another version are ignored).

Each S searched stands for all sets P = S ∪ L, L ⊆ ℒ, at once; `sets_checked` is therefore not comparable with counts of maximal sets in other programs.

## How to run

```sh
THREADS=20 ./run.sh                      # build, controls, then N = 100 … 126
THREADS=8 TO=112 ./run.sh                # stop after N = 112 (LAST=112 works too)
THREADS=20 SKIP_CONTROLS=1 ./run.sh      # resume the target without repeating the controls
python3 check_witness.py results/results.jsonl
python3 table.py results/results.jsonl
```

Environment: `THREADS` (default 8), `FROM` or `FIRST` (default 100), `TO` or `LAST` (default 126), `SKIP_CONTROLS=1`. If a control fails, `run.sh` stops before the target. `run.sh` starts the target at N = 100, so that N = 101 gets the witness of N = 100 as seed; N = 100 is recomputed (a second check of the published value). It can be stopped at any time and started again: finished N are kept (`results/results.jsonl`, `results/state/`), and an interrupted N is restarted from its beginning. Needs g++, GMP and python3.

Single runs: `./mu1200 --N 100 --threads 8` (no seed, no reuse), `--upper U` (decide whether something with Σ 1/p ≤ U covers; prints `none_at_or_below_upper` if not), `--seed p:a,…`, `--load-map`, `--save-map`, `--caps c1,c2,…`, `--only p,q` (one search with the small primes p, q, … left out).

## Controls (`controls.py`, run by `run.sh`)

1. The production path (`driver.py`, with seeds, probes and reuse) for N = 2 … 100; every record re-checked by `check_witness.py`.
2. Brute force for N = 2 … 28: every set of primes and every residue choice for all its primes but the largest, plus, for the largest, the only residue that can finish the covering (the uncovered integers must all lie in one class); compared with μ(N). For N ≤ 20 a literal enumeration of every residue tuple is also run and must agree with that brute force.
3. Every published μ(N) for N ≤ 100 (Moreno ≤ 64, backlands420 3 … 89, Martini 65 … 100): exact fractions, decimals to 10 significant digits, and the published optimal sets.
4. N = 90 … 100 again without reuse, seeds or probes: same μ(N).
5. Must fail: the N = 100 witness with one residue changed so that an integer is uncovered; the same witness with one prime removed; the program with U = μ(N) − 10^−15 for N = 20, 60, 83, 100 must print `none_at_or_below_upper`. Must pass: the witness unchanged, and U = μ(N) must give μ(N).

## Measured times

See `MEASURE.md`.
