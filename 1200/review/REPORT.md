# Blind referee report: claimed exact values of μ(N), N = 101..126 (Erdős #1200)

**Verdict: NO REFUTATION FOUND**

All 26 witnesses are valid, and no set of primes with reciprocal sum strictly below the claimed value covers [1, N] for any N in 101..126.

- 26 of 26 values were decided directly by a complete search.
- 12 of them (102, 110, 111, 112, 116 to 122, 124) are also implied by the monotonicity lemma in section 3.
- Some values were run a second time with a weaker variant of the search (no pair bound), or without symmetry breaking. The results of those cross-checks are in section 5.

## Per-N coverage

Every N from 101 to 126 is **fully decided**. Each row reads as follows:

- "NO_COVER_BELOW_CLAIM" means the complete search found no cover of exact cost strictly below the claim.
- "Near-tie sets checked" lists the prime sets whose sum lies in [claim − 1e-9, claim). Each was decided exactly; see section 2.2.
- The "monotonicity" column is an independent proof of the same lower bound; see section 3.
- Node counts depend on the split depth, so compare them only within a column. Runs `main_101`, `main_126` and `bnb2_101` used split depth 6; all others used 8.

| N | claimed μ(N) | omitted | direct bnb5 verdict | nodes | wall s | near-tie sets checked | also by monotonicity | bnb2 (no pair bound) | bnb5 no symmetry |
|---|---|---|---|---|---|---|---|---|---|
| 101 | 1.221809100239 | [2, 11] | NO_COVER_BELOW_CLAIM | 8215109 | 1.49 | none |  | NO_COVER_BELOW_CLAIM (74517810 nodes) | NO_COVER_BELOW_CLAIM (23121242 nodes) |
| 102 | 1.221809100239 | [2, 11] | NO_COVER_BELOW_CLAIM | 9187880 | 2.07 | none | yes, from N=101 |  |  |
| 103 | 1.211021093468 | [2, 13, 29] | NO_COVER_BELOW_CLAIM | 15362873 | 1.53 | infeasible |  | NO_COVER_BELOW_CLAIM (168312677 nodes) |  |
| 104 | 1.213245787573 | [2, 13, 31] | NO_COVER_BELOW_CLAIM | 15975196 | 1.71 | none |  | NO_COVER_BELOW_CLAIM (193182896 nodes) |  |
| 105 | 1.222248038135 | [2, 13, 43] | NO_COVER_BELOW_CLAIM | 34282972 | 3.97 | none |  | NO_COVER_BELOW_CLAIM (671371856 nodes) |  |
| 106 | 1.229120640980 | [2, 17, 29] | NO_COVER_BELOW_CLAIM | 36891993 | 4.11 | none |  | NO_COVER_BELOW_CLAIM (743372780 nodes) |  |
| 107 | 1.188915580547 | [2, 7] | NO_COVER_BELOW_CLAIM | 6410340 | 0.68 | none |  | NO_COVER_BELOW_CLAIM (72372010 nodes) | NO_COVER_BELOW_CLAIM (12820322 nodes) |
| 108 | 1.220366887861 | [2, 13, 29] | NO_COVER_BELOW_CLAIM | 93541005 | 9.86 | infeasible |  | NO_COVER_BELOW_CLAIM (4680125819 nodes) |  |
| 109 | 1.198089892474 | [2, 7] | NO_COVER_BELOW_CLAIM | 69925231 | 8.91 | none |  | NO_COVER_BELOW_CLAIM (4972668521 nodes) |  |
| 110 | 1.198089892474 | [2, 7] | NO_COVER_BELOW_CLAIM | 64667310 | 13.81 | none | yes, from N=109 |  |  |
| 111 | 1.198089892474 | [2, 7] | NO_COVER_BELOW_CLAIM | 53369652 | 13.37 | none | yes, from N=109 |  |  |
| 112 | 1.198089892474 | [2, 7] | NO_COVER_BELOW_CLAIM | 58006557 | 14.59 | none | yes, from N=109 |  |  |
| 113 | 1.194891257225 | [2, 7, 83] | NO_COVER_BELOW_CLAIM | 448843985 | 55.7 | none |  |  | NO_COVER_BELOW_CLAIM (897687378 nodes) |
| 114 | 1.195703494940 | [2, 7, 89] | NO_COVER_BELOW_CLAIM | 555617080 | 79.78 | none |  |  |  |
| 115 | 1.206939449996 | [2, 7] | NO_COVER_BELOW_CLAIM | 736943361 | 131.69 | none |  |  |  |
| 116 | 1.206939449996 | [2, 7] | NO_COVER_BELOW_CLAIM | 638545537 | 133.96 | none | yes, from N=115 |  |  |
| 117 | 1.206939449996 | [2, 7] | NO_COVER_BELOW_CLAIM | 478333779 | 90.06 | none | yes, from N=115 |  |  |
| 118 | 1.206939449996 | [2, 7] | NO_COVER_BELOW_CLAIM | 368961187 | 81.59 | none | yes, from N=115 |  |  |
| 119 | 1.206939449996 | [2, 7] | NO_COVER_BELOW_CLAIM | 222197253 | 53.09 | none | yes, from N=115 |  |  |
| 120 | 1.206939449996 | [2, 7] | NO_COVER_BELOW_CLAIM | 159279150 | 28.62 | none | yes, from N=115 |  |  |
| 121 | 1.206939449996 | [2, 7] | NO_COVER_BELOW_CLAIM | 118861677 | 21.97 | none | yes, from N=115 |  |  |
| 122 | 1.206939449996 | [2, 7] | NO_COVER_BELOW_CLAIM | 87471099 | 19.94 | none | yes, from N=115 |  |  |
| 123 | 1.234497258042 | [2, 11, 41] | NO_COVER_BELOW_CLAIM | 1466327750 | 327.21 | infeasible |  |  |  |
| 124 | 1.234497258042 | [2, 11, 41] | NO_COVER_BELOW_CLAIM | 1094867762 | 188.41 | infeasible | yes, from N=123 |  |  |
| 125 | 1.237610906199 | [2, 11, 47] | NO_COVER_BELOW_CLAIM | 949566287 | 156.28 | none |  |  |  |
| 126 | 1.248578223594 | [2, 11, 97] | NO_COVER_BELOW_CLAIM | 2578382346 | 340.62 | none |  |  | NO_COVER_BELOW_CLAIM (5178333728 nodes) |

Total wall time of the 26 direct runs: 1785 s


## 1. Witness check

`check_claims.py` uses plain Python integers and Fractions. It checks, for every N:

- residues: one per prime of P, with no repeats;
- P ⊆ primes ≤ N, and `omitted` is exactly the complement of P;
- every n in [1, N] is covered;
- Σ_{p∈P} 1/p equals mu_num/mu_den, and the fraction is reduced;
- mu_decimal is the 12-digit rounding of the fraction.

It also checks two extra things. No prime in P is redundant: removing any single prime uncovers some n. And at every composite N, the claim is not below the claim at N−1.

**Result:** 26/26 OK, no redundant primes, monotone at every composite N.

## 2. Method for optimality (my own code, written from scratch)

### 2.1 First attempt: maximal sets decided by SAT (abandoned as the main engine)

I first built the route the brief suggested: an implicit-hitting-set loop (`referee.py` + `oracle.cpp`).

- **Driver:** exact Fractions; it finds a prime set under the budget that is maximal and not known to be infeasible.
- **Oracle:** CaDiCaL 1.9.5 through its C++ API, run incrementally with assumption literals. It decides the set and returns a failed-assumption core, which the driver minimises.

Measured, this is far too slow:

- N = 30 takes 2.4 s in total.
- At N = 41, single UNSAT queries take 1.5 to 5 s, and the run had not finished after 300 s.
- Adding cardinality (totalizer) constraints for the counting argument did not help (that variant was deleted).

These covering instances are weak for resolution. The final phase, which decides the large primes, is pigeonhole-like. So SAT is kept only as an independent cross-check for small N (section 4).

### 2.2 Main engine: cost-bounded branch and bound over (prime, class) with all primes optional (`bnb5.cpp`)

**Search space.** Primes ≤ N are taken in increasing order. At each prime p there are two kinds of choice: skip p, or choose a class a with class_a ∩ U ≠ ∅, where U is the set still uncovered. There is no per-set enumeration: the choice of prime set is part of the search. The search reports any complete cover whose cost is below the limit.

**Completeness.** Take any cover of cost < C. Drop every prime whose class meets no element that is still uncovered when that prime is reached. The result is a cover that costs no more and appears as a leaf of the tree. Only two things prune the tree, and both are valid:

- *Bound 1, fractional knapsack.* Each remaining prime q has capacity m_q(U) = max_a |U ∩ class_a(q)| and cost 1/q. Any completion picks a set R of remaining primes with Σ_{q∈R} m_q ≥ |U|. So its cost is at least the fractional-knapsack minimum. If the total capacity is below |U|, the node is infeasible.
- *Bound 2, pair or matching bound (new in bnb5).* Let L be the remaining primes q ≥ N/2. Their classes have at most 2 elements in [1, N], and a 2-element class {a, a+q} has a ≤ N/2 < a+q. So these pairs are edges of a bipartite graph G on U, low side against high side.
  - Lemma: k classes of L cover at most k + ν(G) elements of U, where ν(G) is the maximum matching. Proof: the vertices of an edge set F satisfy |V(F)| ≤ |F| + (number of tree components) ≤ |F| + ν(F) ≤ |F| + ν(G), and each singleton class adds 1.
  - Any completion that uses k primes of L costs at least the k smallest costs in L, plus the fractional knapsack of the other remaining primes for the |U| − k − min(ν, k) elements left over. The bound is the minimum of that over k.
  - ν is computed exactly with augmenting paths (Kuhn's algorithm) on 128-bit bitsets. It is also capped by the number of primes in L that have a pair available.
- *Exact tail.* If every remaining prime has capacity ≤ 1, the cheapest completion is exact: the |U| cheapest remaining primes, one element each. It is reported or pruned on that basis.

**Symmetry.** The reflection n ↦ N+1−n maps class a mod p to (N+1−a) mod p. It preserves [1, N], every prime and every cost. While every choice so far is a fixed point of the reflection, U is reflection-invariant. At the first prime whose chosen class is not a fixed point, the search keeps only a < mirror(a). Any cover, or its mirror image (which has the same prime set and cost), satisfies this condition. This gives exactly half the nodes; compare the `--no-symmetry` runs.

**Exact arithmetic.** Costs inside the search are long double (64-bit mantissa); the accumulated error is below 1e-17. The comparison with the claim C is made safe as follows:

1. Python first lists, exactly, every set of primes ≤ N with Σ1/p in [C − δ, C), for δ = 1e-9. It uses meet-in-the-middle with a float prefilter widened by 1e-9, then Fractions.
2. Each such set is decided on its own, with a search restricted to its primes (`--allowed`, no cost limit).
3. The main search runs with limit C − δ/2. Any cover of exact cost < C has, by step 1, exact cost < C − δ, so float error can never prune it.
4. Every reported cover is re-verified in Python: it must cover [1, N], and its cost is recomputed exactly with Fractions.

**Parallelism.** Nodes at depth 8 are dealt round-robin to 8 processes; runs `main_101`, `main_126` and `bnb2_101` used depth 6. Nodes above that depth are expanded identically by every part, and pruning is deterministic, so the parts together cover the whole tree. Runs were pinned to cores 0-7 with nice 10.

### 2.3 Implementations

- `bnb.cpp` (v1): plain capacity code, no symmetry, bound 1 only.
- `bnb2.cpp`: v1 plus symmetry and bit-sliced capacities. With `--no-symmetry` it reproduces v1's node counts exactly (N = 60, 70, 80, 90).
- `bnb5.cpp`: bnb2 plus bound 2 (`--matching` gives the exact ν; without it, ν is replaced by the smaller side of the bipartite graph). With `--no-pair-bound` it reproduces bnb2's node count exactly at N = 90 (10,895,169 nodes); with `--matching` it needs 729,022 nodes.

All main runs used `bnb5 --matching`. The driver is `run_bnb.py`, the queue is `run_queue.sh`, the table comes from `make_tables.py`, and `summarize.py` prints a short summary.

## 3. Monotonicity lemma (for the plateaus)

If N is composite, then μ(N) ≥ μ(N−1). Proof: every prime of an admissible set for N is ≤ N−1, and the same residues cover [1, N−1].

102, 110 to 112, 116 to 122 and 124 are composite, and each has the same claim as its predecessor. So the direct results at 101, 109 and 115 already give the lower bounds for those values, and the witnesses give the upper bounds. All of these were also run directly; see the table.

## 4. Controls

| Control | Engine(s) | Result |
|---|---|---|
| Confirm published μ(N), N = 41..100 (41–64 from e7upng decimals, rebuilt to the unique exact set; 65–100 exact from rolottr data): no cover strictly below | bnb2, bnb5 | 60/60 and 60/60 |
| Must fail: false claim = published + 1e-9 must be refuted (a cover is found and verified exactly) | bnb2, bnb5 | 60/60 and 60/60 |
| From scratch, no published input (minimise), N = 2..100 | bnb2, bnb5 | agree on all 99 N; equal to published for all 60 of N = 41..100; μ(28) = 24403493/17160990 = 1.4220…, the maximum for N ≤ 40 quoted in e7upng; μ = ∞ at N = 2, 4, 6, 10 |
| SAT cross-check: CaDiCaL implicit hitting set against bnb2, from scratch, N = 2..32 | SAT, bnb2 | 31/31 identical exact μ |
| Sets that must not cover: all primes ≤ N for N = 4, 6, 10; {3, 5, 7} at N = 60; all but {2,3} and all but {2,5} at N = 100; all but {2,3} at N = 64 | bnb2 | 7/7 report no cover |
| Random differential test, bnb2 against bnb5: N = 20..75, random subsets of primes, random limits | both | 400 trials, 0 disagreements (77 covers found, 323 none) |
| Threshold-targeted differential test: exact minimum by bnb2, then bnb5 must find a cover at min + 1e-9 and none at min − 1e-9, with equal minima | both | 150 trials at N = 25..85 and 20 trials at N = 86..100; 0 failures |

Logs: `logs/controls.log` (bnb2 and SAT), `logs/controls_bnb5*.log`, `logs/diff1.out` to `logs/diff3.out`.

## 5. Cross-checks at the target N

These runs repeat a target N with a weaker or different configuration of the same search:

- **bnb2 (no pair bound, so bound 2 is not involved):** N = 101, 103, 104, 105, 106, 107, 108, 109. All return NO_COVER_BELOW_CLAIM. They explore 9 to 71 times as many nodes as bnb5; for example, N = 109 took 4.97e9 nodes against 7.0e7.
- **bnb5 with symmetry breaking off:** N = 101, 107, 113, 126. All return NO_COVER_BELOW_CLAIM. At N = 113 and N = 126 the node counts are 2.00 and 2.01 times the symmetric runs, as expected.
- **Abandoned runs, not counted:** a first bnb2 run at N = 126 (stopped after 16 minutes to switch to bnb5), and the SAT pipeline at N ≥ 41.
- **Not done:** bnb2 cross-checks at N ≥ 113. They would take roughly 30 to 100 or more times the bnb5 time and did not fit the compute cap.

## 6. Timings

All main runs: 8 processes on cores 0-7, nice 10, sharing those cores with other short-lane jobs. My processes got roughly 40 to 100 % of a core each.

| Run | Wall time |
|---|---|
| 26 direct bnb5 runs, total | 1785 s |
| Largest: N = 126 | 341 s (2.58e9 nodes) |
| N = 123 | 327 s |
| N = 124 | 188 s |
| N = 125 | 156 s |
| N = 116 | 134 s |
| N = 115 | 132 s |
| Each other N | under 100 s |
| bnb2 cross-checks at N = 108 and 109 | 423 s and 415 s |
| No-symmetry run at N = 126 | 556 s |
| bnb5 controls (confirm, must-fail and from-scratch, N ≤ 100) | 83 s |
| bnb2 controls | 855 s |
| SAT cross-check, N ≤ 32 | 42 s |

Total session compute, including the abandoned attempts: about 1 h 40 min of wall time on at most 8 cores.

## 7. Anything wrong or suspicious

I found nothing wrong in the claims. Points worth knowing:

- **Near-ties below the claim.** Some prime sets have a reciprocal sum just below the claimed value:
  - At N = 103 and N = 108: the set that omits {3, 11, 19, 23, 37, 59, 71, 83, 89, 103} (it contains 2; at 108 it also contains 107) sits 8.19e-10 below the claim.
  - At N = 123 and N = 124: the set that omits {3, 13, 17, 23, 47, 59, 73, 83, 97, 101, 103, 113} sits 7.57e-10 below the claim.

  My exact window step lists these sets, and a restricted search decides them: none of them covers. A program that compares costs in floating point with a tolerance near 1e-9 could misjudge these sets in either direction. If the claimant's program uses floats anywhere in its pruning, these are the four places to look at first. The claims themselves agree with my exact answer.
- **Monotonicity.** The claims are monotone at every composite N, as they must be. The drops at 103, 107, 109 and 113 come right after a new prime, as expected.
- **Witnesses.** Every witness is irredundant, and every fraction is reduced and matches its decimal.
- **Search sizes.** The node counts across N show no anomaly. Within a plateau, the count shrinks as N grows (116 → 122) because the budget stays fixed while the interval gets longer.

## Files

All files are under this folder:

- **Sources:** `bnb.cpp`, `bnb2.cpp`, `bnb5.cpp`, `oracle.cpp`, `referee.py`, `run_bnb.py`, `run_queue.sh`, `controls.py`, `diff_test.py`, `diff_test2.py`, `check_claims.py`, `summarize.py`, `make_tables.py`.
- **Published values used for controls:** `published_65_100.json` (rolottr data) and the 41–64 decimals hard-coded in `controls.py`.
- **Results and logs:** `results/*.json` (one per run: claim, limit, window sets, nodes, per-part seconds, verdict), `logs/queue.log`, `logs/controls*.log`, `logs/diff*.out`.
