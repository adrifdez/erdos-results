# Referee report: claims on Erdős #461 (m(70..90))

Referee: an AI model (Claude, Anthropic), acting as an independent checker. No human has reviewed this report.

Inputs read: `review/claims.md` and `review/witnesses.txt` only. Nothing else under `problems/461/` was opened, and no third-party code for this problem was consulted. All code below was written from scratch for this review and lives in `review/referee/`. Heavy runs were done on a separate compute server, at most 3 processes at once. Wall clock used: about 2 h 50 min (01:57 to about 04:47 CET on 2026-12-31).

Notation as in claims.md: s_t(m) = ∏_{p<t} p^{v_p(m)}, f(n,t) = #{s_t(m) : n < m ≤ n+t}, m(t) = min_{n≥0} f(n,t). Positions in the window are j = 0..t−1 (m = n+1+j).

---

## Claim 1: f(n,t+1) ≥ f(n,t), hence m(t+1) ≥ m(t)

**Proof (referee's own).** Let W = [n+1, n+t] and W' = W ∪ {n+t+1}. The primes below t+1 are the primes below t, plus t itself when t is prime. Write g(x) for the part of x made of primes < t. Then s_t(m) = g(s_{t+1}(m)), so {s_t(m) : m ∈ W} = g({s_{t+1}(m) : m ∈ W}). A map never increases the size of a finite set, so f(n,t) ≤ #{s_{t+1}(m) : m ∈ W} ≤ #{s_{t+1}(m) : m ∈ W'} = f(n,t+1). For any n, f(n,t+1) ≥ f(n,t) ≥ m(t). Taking the minimum over n (it exists because the values are positive integers) gives m(t+1) ≥ m(t). ∎

**Numerical test** (`claim1_check.py`, literal definition with trial division by every prime < t): for every t = 2..100 the n tested were 0..399, 150 random n < 10^6, 150 random n < 10^30, and the 21 witness numbers of claim 2 shifted by −5..+5. That is 92,169 (n,t) pairs, run in 17 s. **0 violations** (`claim1_check.out`).

**Verdict: NOT REFUTED.** Proved; the test agrees.

---

## Claim 2: the 21 witnesses

Two checkers that share no code:

- `witness_check.py` (Python, exact integers). It checks that the moduli are exactly p^{a_p} for all primes p < t in increasing order, with a_p least such that p^{a_p} ≥ t, and that each residue lies in [0, q). It then builds n by CRT, checks every congruence, and computes f(n,t) by trial division by every prime < t. As a periodicity sanity check it also computes f(n+M,t) and f(n+7M,t).
- `gp_witness_check.gp` (PARI/GP `chinese`, `valuation`, `Set`).

Results (`witness_check.out`, `gp_witness_check.out`): all 21 lines (t = 70..90) pass in both. The moduli are as described (3^5 = 243 appears exactly from t = 82 on). n has 54 to 73 digits. f(n,t) equals the stated ub exactly in every line, and f(n+M,t) = f(n+7M,t) = f(n,t). The ub values are exactly the m(t) values of claim 4.

Controls that must fail (`controls_witness.py`, `controls_witness.out`):
- each ub lowered by 1: 21 of 21 rejected;
- modulus 128 replaced by 64: 21 of 21 rejected;
- one residue changed at random, for information only: 401 of 454 rejected. The rest stay valid because many residues mod q² are equivalent.

**Verdict: NOT REFUTED.** All 21 witnesses were verified twice, by independent programs.

---

## Claim 3: no n with f(n,t) ≤ b for the nine pairs

### Reduction (proved by the referee)

**Lemma A (truncation and periodicity).** Let a_p be least with p^{a_p} ≥ t and λ_p(m) = min(v_p(m), a_p). Take distinct m, m' in one window. If s_t(m) = s_t(m') then λ_p(m) = λ_p(m') for all p < t. Conversely, suppose the λ_p agree for all p < t. Where the common value is < a_p, the valuations are equal. Where it equals a_p, p^{a_p} would divide m − m', with 0 < |m−m'| < t ≤ p^{a_p}, which is impossible. So f(n,t) is the number of distinct vectors (λ_p(n+1+j))_{p<t} over j, and depends only on (n mod p^{a_p})_p. This proves the periodicity remark of claims.md. By CRT, every combination of residues occurs for some n ≥ 0.

**Partition view.** For each prime p, its residue gives a level vector j ↦ λ_p(n+1+j), which partitions the positions. f is the number of blocks of the common refinement. The refinement over any subset of the primes has at most f blocks, so its block count is a lower bound.

**Lemma B (top-level dominance).** At most one position has λ_p = a_p. Take a configuration where position j has level a_p. Lowering it to a_p − 1, with all else unchanged and the result realisable, cannot raise f: originally j is alone in its block, and every other position keeps its vector. Two uses:
- *Base primes* (p(p−1) < t; for 43 ≤ t ≤ 110 these are 2, 3, 5, 7). All residues mod p^{a_p} are enumerated, duplicate level vectors are removed, and a pattern is dropped when its lowered version also occurs.
- *Large primes* (p(p−1) ≥ t, so p² > t and a_p = 2). At most ⌈t/p⌉ ≤ p−1 window positions are ≡ o (mod p), so some lift of o mod p² hits none of them. Hence WLOG λ_p ∈ {0,1}, and the choice is just an offset o mod p.

**Lemma C (free placement).** Let π be the current partition. Suppose a remaining large prime has an option that leaves π unchanged (its hit set is a union of blocks). Fixing it there loses nothing: for any completion with that prime elsewhere, moving it there gives a coarser final partition. Partitions only refine as primes are added, so such a prime stays free; it is dropped.

**Search (`search461.c`).**
- Enumerate the base patterns (2, 3, 5, 7), pruning when the partial block count exceeds b.
- For each base, run a DFS over the large primes:
  1. drop free primes (Lemma C);
  2. compute, for each remaining prime, the number of blocks each offset would split;
  3. branch on the prime with the fewest offsets whose split count is ≤ b − current count, and prune if some prime has none.

Each branch raises the count by ≥ 1, so the depth is ≤ b. A FOUND line is turned into n by `verify_found.py`: it lifts each large-prime offset to a residue mod q² hitting no window position, combines by CRT, and checks the literal f.

### Validation of the search

1. **Full-period brute force** (`brute461.c`, literal f for every n in [0, M), M = ∏ p^{a_p}; M = 64,033,200 at t = 13, 12 s). For t = 2..13: m = 1,2,3,3,4,4,5,5,6,6,7,7. `search461` finds a witness at b = m and reports NONE at b = m−1 for each of these t, and every witness passes the literal check (`small_search.out`).
2. **Published m(65..69) = 32,32,32,33,33.** `search461` reports NONE at m−1 (28–45 s) and FOUND at m (≤ 2.2 s) for all five t. The five witnesses pass the literal check (`validation_65.out`, `validation_66_69.out`, `validation_65_69_found.txt`: VERIFY_ALL_OK).
3. **Second search of a different design: `search2.py`** (Python). It uses no dominance and no λ ≤ 1 reduction (every distinct level pattern mod p^{a_p} of every prime, level 2 included), no lookahead, and a fixed prime order; it uses only the general Lemma C. It agrees with brute force for t = 2..13, and with `search461` for t = 14..34 (42 of 42 runs: NONE at m−1, FOUND at m, witnesses literally checked; `search2_compare.txt`). It was stopped at t = 35 for time; it already needed 293 s at t = 34.
4. **SAT encoding with no reductions at all** (`sat461.py` + CaDiCaL 1.7.3):
   - variables: one per distinct level pattern of each prime (all residues mod p^{a_p}), "same(i,j)" for each pair of positions, first-occurrence flags, and a sequential counter enforcing ≤ b;
   - soundness: from any model, choosing one true pattern per prime gives a real n with f ≤ b; completeness: a real n gives a model;
   - results: it agrees with brute force at t = 2..13 (UNSAT at m−1, SAT at m, models decoded and literally checked). It is UNSAT at m−1 for t = 20, 24, 28, 32, 36, 40, 44, 48 (0.4 s up to 707 s at t = 48), and SAT at m for t = 32, 36, 40, 44, with the decoded n checked literally (`sat_small.log`, `sat_scale.log`, `sat_scale2.log`);
   - t = 52, b = 25 hit the 1800 s limit (inconclusive). The cost roughly doubles every 2 to 4 steps of t, so this route cannot reach t = 70.
5. **`search461v.c`**, a second C implementation: same plan, but its splitting and refinement code was written separately and checks itself on every branch. Its flags switch off reductions: `nodom` (no Lemma B for base primes), `squares` (large primes may also put one position at level 2, so no λ ≤ 1 reduction) and `nolook`.
   - All three off: it agrees with the m table for t = 2..39 (76 runs; `variant_small.out`, `variant_table.out`, 38 witnesses verified in `variant_verify.out`).
   - `nodom`, i.e. without base dominance: (55,26) NONE in 98 s on 12.9 M bases; (60,28) NONE in 193 s; (65,31) NONE in 1038 s on 90.8 M bases; **(70,33) NONE in 1295 s on 109.1 M bases**; **(73,34) NONE in 1717 s on 117.0 M bases**. FOUND at (55,27), (60,29), (65,32).
   - `squares`, i.e. without the large-prime λ ≤ 1 reduction: **(70,33) NONE in 674 s**; **(73,34) NONE in 1052 s**; **(76,35) NONE in 1190 s**; (77,36) reached the 1800 s limit without an answer (inconclusive; `variant_squares3.log`, where the empty result field marks the timeout); (90,41) reached the 3600 s limit without an answer (inconclusive; `variant_squares90.log`). FOUND at (70,34).
   - default flags (the same reductions, but separately written code): **all nine claimed pairs NONE**. (70,33) 49 s, (73,34) 65 s, (76,35) 86 s, (77,36) 177 s, (80,37) 223 s, (83,38) 221 s, (85,39) 281 s, (88,40) 296 s, (90,41) 531 s. For every pair the base and node counts are exactly those of `search461`.
   - `nolook`: (65,31) NONE with the same node count as with the lookahead, so the lookahead adds no pruning beyond the viability test.
   - All variant witnesses pass the literal check (`variant_targeted_found.txt` → VERIFY_ALL_OK). Logs: `variant_nodom.log`, `variant_nodom70.log`, `variant_nodom73.log`, `variant_squares.log`, `variant_squares2.log`, `variant_squares3.log`, `variant_squares90.log`, `variant_default.log`, `variant_default2.log`, `variant_default3.log`.
6. **m(t) table for t = 14..64 from `search461`** (`mtable_search461.txt`; all 51 witnesses literally verified, `mtable_verify.txt`: VERIFY_ALL_OK): 8,8,9,9,10,10,11,11,12,12,13,13,14,14,15,15,16,16,17,17,18,18,19,19,20,20,21,21,22,22,22,23,23,23,24,24,25,25,26,27,27,27,28,28,28,29,29,30,30,31,31. Together with 32,32,32,33,33 at 65..69 it is non-decreasing, as claim 1 requires.
7. **Controls that must produce a witness** (b one above each claimed pair): (70,34), (73,35), (76,36), (77,37), (80,38), (83,39), (85,40), (88,41) and (90,42) all returned FOUND in 0.1–7.5 s. All nine witnesses pass the literal check (`positive_controls.out`, `positive_controls_verify.out`: VERIFY_ALL_OK), so the program does not just answer NONE at these sizes.

### Results on the claimed pairs (`search461`; `claim3_outputs/`, `claim3_progress.log`)

| t | b | result | wall time (s) | bases after pruning | DFS nodes | base patterns (2·3·5·7) | large primes |
|---|---|---|---|---|---|---|---|
| 70 | 33 | NONE | 147.8 | 4,704,504 | 11,268,600 | 70·59·25·49 | 15 |
| 73 | 34 | NONE | 93.5 | 5,488,977 | 14,156,133 | 73·65·25·49 | 16 |
| 76 | 35 | NONE | 175.8 | 6,348,184 | 16,925,300 | 76·71·25·49 | 17 |
| 77 | 36 | NONE | 231.8 | 6,788,351 | 29,566,150 | 77·73·25·49 | 17 |
| 80 | 37 | NONE | 341.5 | 7,667,438 | 36,047,086 | 80·79·25·49 | 18 |
| 83 | 38 | NONE | 421.3 | 8,171,833 | 42,019,906 | 83·81·25·49 | 18 |
| 85 | 39 | NONE | 554.2 | 8,399,471 | 55,420,626 | 85·81·25·49 | 19 |
| 88 | 40 | NONE | 571.2 | 8,705,604 | 60,992,962 | 88·81·25·49 | 19 |
| 90 | 41 | NONE | 415.8 | 8,916,832 | 78,600,228 | 90·81·25·49 | 20 |

Two streams ran in parallel on the shared lane, so the times are indicative only.

**Coverage.** All nine pairs were decided exhaustively, with NONE every time, which agrees with claim 3.
- At the claimed sizes, every pair was decided by two separately written C implementations, `search461` and `search461v` with default flags, with identical node counts.
- NONE was also obtained with the base-dominance reduction removed, for (70,33) and (73,34).
- NONE was also obtained with the large-prime λ ≤ 1 reduction removed, for (70,33), (73,34) and (76,35). For (77,36) and (90,41) that run hit its time limit.
- The other pairs rely on those reductions, which are proved above and were tested at these sizes on the pairs listed.
- These answers are not machine-checkable certificates. They rest on Lemmas A–C and on the code.
- The code was cross-checked by brute force (t ≤ 13), by two programs that use none of its reductions (t ≤ 34 and t ≤ 48), by the published values at 65..69, and by positive controls at every claimed t.

**Verdict: NOT REFUTED.**

---

## Claim 4: m(70..90)

`claim4_check.py` (`claim4_check.out`) takes, for each t = 70..90:
- the lower bound max{b+1 : (t',b) in claim 3, t' ≤ t}, valid by claims 1 and 3;
- the upper bound given by the claim-2 witness.

For every t the two bounds coincide and equal the claimed value: 34,34,34,35,35,35,36,37,37,37,38,38,38,39,39,40,40,40,41,41,42. Monotonicity is needed for the t that have no pair of their own (for example m(71) ≥ m(70) ≥ 34).

**Verdict: NOT REFUTED.** It follows from claims 1–3, each of which was confirmed independently above.

---

## Caveats

- The definition used is the one in claims.md (primes p < t, window [n+1, n+t]). The referee did not compare it with the original problem statement, because erdosproblems.com is not read in this project.
- Claim 3 is confirmed by exhaustive searches that rest on proved lemmas and on code, not by a certificate. The SAT route, which could give a DRAT certificate, was too slow beyond t ≈ 50.

## Files

All in this folder (`review/`):
- code: `witness_check.py`, `gp_witness_check.gp`, `controls_witness.py`, `claim1_check.py`, `brute461.c`, `search461.c`, `search461v.c`, `search2.py`, `sat461.py`, `verify_found.py`, `claim4_check.py`
- drivers: `run_pairs.sh`, `cross_check.sh`, `controls_batch.sh`, `variant_runs.sh`, `sat_run.sh`
- outputs: the `*.out`, `*.log` and `*.txt` files named above, and `claim3_outputs/`

OVERALL: NO REFUTATION FOUND
