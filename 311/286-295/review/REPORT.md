# Blind referee report: Erdős #311, δ(N) for N = 286…295

An AI referee wrote this report on 2027-01-01. No human has reviewed it.

The referee was not told how the claims were produced. It read only these files:
- `review/claims_286_295.md`;
- `review/data/witnesses_286_295.txt`;
- the earlier referee's folder `review/referee/` (code, logs, `REPORT.md`).

The referee did not open the producers' code or any other file under `problems/311/`. All computation ran on a separate compute server, between 02:48 and about 04:05 UTC on the server clock. It used at most 8 threads, pinned to cores 8–15 with `nice -n 19`, with `ulimit -v` at 40 GB.

δ(N) = min over A ⊆ {1..N} of |1 − Σ_{n∈A} 1/n|, over the nonzero values. Write:
- L = lcm(1..N);
- D(A) = Σ_{n∈A} L/n − L, an integer;
- D > 0 means S > 1.

Then δ(N) = min |D|/L over D ≠ 0.

## 1. Verdict per N

All four searches use the window 0 < |D| ≤ 2·claim·L. "below / at" counts the residue survivors with |D| < claim·L and with |D| = claim·L.

| N | claimed δ(N) ≈ | side | submitted witness (exact) | C, rule ratio: below / at | C, rule prime: below / at | A: minimum | B: below / at | own witness (A) | survivor lists A = B = C-ratio = C-prime | verdict |
|---|---|---|---|---|---|---|---|---|---|---|
| 286 | 3.308488e-50 | S < 1 | OK, 69 elements, max 284 | 0 / 1 | 0 / 1 | MATCHES_CLAIM, S < 1 | 0 / 1 | 67 elements, verified | identical (1) | CONFIRMED |
| 287 | 3.308488e-50 | S < 1 | OK, 69, max 284 | 0 / 1 | 0 / 1 | MATCHES_CLAIM, S < 1 | 0 / 1 | 67, verified | identical (1) | CONFIRMED |
| 288 | 3.308488e-50 | S < 1 | OK, 69, max 284 | 0 / 1 | 0 / 1 | MATCHES_CLAIM, S < 1 | 0 / 1 | 67, verified | identical (1) | CONFIRMED |
| 289 | 3.308488e-50 | S < 1 | OK, 69, max 284 | 0 / 1 | 0 / 1 | MATCHES_CLAIM, S < 1 | 0 / 1 | 67, verified | identical (1) | CONFIRMED |
| 290 | 3.308488e-50 | S < 1 | OK, 69, max 284 | 0 / 1 | 0 / 1 | MATCHES_CLAIM, S < 1 | 0 / 1 | 67, verified | identical (1) | CONFIRMED |
| 291 | 2.082115e-50 | S < 1 | OK, 73, max 291 | 0 / 1 | 0 / 1 | MATCHES_CLAIM, S < 1 | 0 / 1 | 73, verified | identical (2) | CONFIRMED |
| 292 | 2.082115e-50 | S < 1 | OK, 73, max 291 | 0 / 1 | 0 / 1 | MATCHES_CLAIM, S < 1 | 0 / 1 | 73, verified | identical (2) | CONFIRMED |
| 293 | 1.121984e-50 | S > 1 | OK, 82, max 293 | 0 / 1 | 0 / 1 | MATCHES_CLAIM, S > 1 | 0 / 1 | 83, verified | identical (3) | CONFIRMED |
| 294 | 1.121984e-50 | S > 1 | OK, 82, max 293 | 0 / 1 | 0 / 1 | MATCHES_CLAIM, S > 1 | 0 / 1 | 83, verified | identical (3) | CONFIRMED |
| 295 | 2.847390e-51 | S > 1 | OK, 72, max 295 | 0 / 1 | 0 / 1 | MATCHES_CLAIM, S > 1 | 0 / 1 | 72, verified | identical (1) | CONFIRMED |

In every row:
- No residue survivor has 0 < |D| < claim·L, in any of the four searches.
- Exactly one survivor has |D| = claim·L, on the claimed side.
- That value is attained by the submitted witness and by an independently reconstructed witness, both checked in exact arithmetic.

So δ(N) = claimed value for N = 286…295.

## 2. What was checked, and how

### 2.1 Witnesses (exact)

Two checkers were run.

**`check_witnesses.py`** (the earlier referee's, unchanged), in `Fraction` arithmetic, for all 10 lines:
- elements distinct and in [1, N];
- |1 − S| equal to the claimed fraction;
- side equal to the claimed side.

Log: `logs/witness_check_submitted_286_295.txt`.

**`check_286_295.py`** (new). It repeats those checks and adds:
- an integer check: |Σ L/n − L| = claim·L, with claim·L an integer;
- that each claimed fraction is in lowest terms;
- that claim and witness rows match one to one;
- the sequence checks of §2.5.

Log: `logs/check_sequence_286_295.txt`. Result: ALL CHECKS OK.

Signed D of the submitted witnesses:

| N | D = Σ L/n − L |
|---|---|
| 286–288 | −59877692177121996068814561820001674247945388121247838462957776527577446558088 |
| 289–290 | −1017920767011073933169847550940028462215071598061213253870282200968816591487496 (= 17 × the above, since L gains a factor 17 at 289) |
| 291–292 | −640603194880091180989848253162716465829636288865834263363257248027263246089673 |
| 293–294 | +101143673379019945650436555505204225161617913638782149668906577489972131748096042 |
| 295 | +25668411394520385278916057549781688229496797190275662038344923178945030927142140 |

### 2.2 Lower bound: the residue condition

Let p be prime. Since p | L, D ≡ Σ_{n∈A} (L/n mod p) (mod p). So D mod p must lie in R_p, the set of subset sums mod p of {L/n mod p : 1 ≤ n ≤ N}.

This is a necessary condition only. The earlier referee derived R_p from the top layer {n : v_p(n) = k}, where p^k ≤ N < p^{k+1}. The new program C recomputes it directly from the definition: it reduces every L/n mod p with GMP, for all n ≤ N, and takes the subset-sum closure. It does not assume the top-layer lemma. For N = 286…295 the restricted primes (|R_p| < p) are:
- 3, 5, 11, 13;
- 17, from N = 289 on;
- every prime from 37 to N, except 41 for N ≥ 287.

That is 53 to 55 primes. Structure changes in this range:
- 287 = 7·41 makes 41 unrestricted.
- 289 = 17² makes 17 restricted (2 residues) and multiplies L by 17.
- 293 is a new prime with 2 residues.
- 295 = 5·59 doubles |R_59| from 16 to 32.

Every integer D with 0 < |D| ≤ W, W = 2·claim·L, that satisfies all restricted residue conditions is listed exhaustively. A subset E of restricted primes with product Q_E > 2W+1 is enumerated by meet-in-the-middle over the CRT, and the remaining primes filter the hits. This is complete for any choice of E, because every D in the window is the centred CRT value of its own residue tuple.

### 2.3 Four searches

All four were run on every N = 286…295, with window 2×.

**Program C, new: `delta311c.cpp`, C++ with GMP.** Written for this round and not derived from A or B.
- **Arithmetic.** It works in exact 384-bit multi-limb arithmetic mod Q_E, with no fixed-point approximation. D mod p comes from GMP's `mpn_mod_1`.
- **Lists.** One half of E is stored and sorted (2^24 or 2^25 entries); the other half is streamed with an odometer (2^25 to 2^29 tuples).
- **Lookup.** Candidates are found through a directory indexed by the top bits of the value mod Q_E.
- **Self-check.** Every hit in the window is checked: D mod p must equal the enumerated residue for every p ∈ E. The total `selfcheck_failures` was 0 in every run.
- **L.** L is computed as a product of prime powers and asserted equal to the iterated lcm(1..N).
- **Two selection rules for E:**
  - `ratio`: filter bits per enumerated bit, target 2^24 hits;
  - `prime`: 2-residue primes first, largest p first, target 2^27 hits.
  
  The two rules give different E sets and very different hit counts. At N = 293, for example, `ratio` enumerates 89 and 97 but not 3, 5 and 11, and `prime` does the opposite; they give 4 310 550 and 112 736 209 hits.

**Program A: `delta311.cpp`, the earlier referee's, unchanged.** Its Stage 1 uses 128-bit fixed-point CRT fractions with an error margin and exact GMP recomputation. Its Stage 2 builds an explicit witness for the smallest survivor by a prime-by-prime exact search.

**Program B: `stage1_exact.py`, the earlier referee's, unchanged.** Pure Python, exact big integers, `perbit` ranking with a cap of 52 bits.

Statistics (times are wall clock; C and A used 8 threads, B one):

| N | C-ratio: E bits / hits / time | C-prime: E bits / hits / time | A: E bits / exact candidates / time | B: E bits / in window / time | survivors |
|---|---|---|---|---|---|
| 286 | 51 / 1 589 724 / 7.0 s | 49 / 11 780 807 / 5.6 s | 51 / 1 589 724 / 37.7 s | 51 / 1 589 724 / 438 s | 1 |
| 287 | 51 / 1 589 724 / 6.9 s | 49 / 11 780 807 / 5.7 s | 51 / 1 589 724 / 36.6 s | 51 / 1 589 724 / 435 s | 1 |
| 288 | 51 / 1 589 724 / 6.9 s | 49 / 11 780 807 / 5.6 s | 51 / 1 589 724 / 37.6 s | 51 / 1 589 724 / 454 s | 1 |
| 289 | 52 / 3 179 641 / 11.2 s | 50 / 23 562 646 / 9.2 s | 50 / 23 562 646 / 35.8 s | 52 / 3 179 641 / 556 s | 1 |
| 290 | 52 / 3 179 641 / 11.3 s | 50 / 23 562 646 / 9.1 s | 50 / 23 562 646 / 36.1 s | 52 / 3 179 641 / 568 s | 1 |
| 291 | 53 / 4 000 636 / 20.0 s | 50 / 130 755 584 / 27.2 s | 51 / 29 656 190 / 45.1 s | 50 / 44 482 825 / 319 s | 2 |
| 292 | 53 / 4 000 636 / 20.0 s | 50 / 130 755 584 / 27.6 s | 51 / 29 656 190 / 46.4 s | 50 / 44 482 825 / 321 s | 2 |
| 293 | 54 / 4 310 550 / 36.7 s | 53 / 112 736 209 / 41.1 s | 51 / 47 948 224 / 51.4 s | 51 / 47 948 224 / 517 s | 3 |
| 294 | 54 / 4 310 550 / 37.7 s | 53 / 112 736 209 / 41.1 s | 51 / 47 948 224 / 51.7 s | 51 / 47 948 224 / 508 s | 3 |
| 295 | 51 / 12 169 044 / 9.2 s | 49 / 98 347 187 / 20.1 s | 51 / 12 169 044 / 40.2 s | 51 / 12 169 044 / 469 s | 1 |

When two runs enumerate the same E, their hit counts agree exactly, a further consistency check. With different E, they differ as expected.

**Survivor lists.** They are identical across A, B, C-ratio and C-prime for all 10 N (compared by hash of the sorted list: `logs/cross_implementation_286_295.txt`). The survivors other than claim·L are:
- **N = 291, 292:** D = −1017920767…487496 = −δ(290)·L. The N = 290 optimum stays available, at 1.589 × claim.
- **N = 293, 294:**
  - D = +138278771…300660, at 1.367 × claim, S > 1;
  - D = −187696736…274189 = 293 · D(292), at 1.856 × claim.

**Attainment and feasibility of every survivor.** Program A reconstructed a witness for claim·L at every N (`logs/progA_286_295.log`). Those ten own witnesses were re-verified with `check_witnesses.py` (`logs/witness_check_own_286_295.txt`, `logs/own_witnesses_286_295.txt`). They coincide with the submitted ones at 291–292 and differ elsewhere, with the same value and side.

A was also run in "evaluate all survivors" mode at N = 288…295 (`logs/progA_all_survivors_286_295.log`): every survivor in the 2× window is feasible, and none is infeasible. The cross-N check (`monotone_check.py`, the earlier referee's) finds every feasible D at N = 288, 290, 292 and 294, scaled by L(N+1)/L(N), feasible at N+1 whenever it lies inside the window. Nothing is missing (`logs/monotone_286_295.txt`).

### 2.4 Controls

**Controls that must pass (all passed; `logs/controls_pass_286_295.log`, `logs/brute_compare_286_295.txt`):**
- **Earlier confirmed rows.** Program C, both rules, at N = 283, 284 and 285 with the values confirmed in the earlier round: below = 0, at = 1. Their survivor lists are identical to the earlier referee's program-A survivor lists (hashes 37b91a4d, 64578607, 64578607).
- **Earlier values with program A.** It reproduces the published δ(220) and the confirmed δ(232): MATCHES_CLAIM.
- **Completeness against brute force.** Program C was compared with `brute311` (plain meet-in-the-middle over all 2^N subsets, no number theory) at N = 26, 27, 30 (window 100×) and 33, 37, 40, 43, 45, 46, 48, 50 (window 1000×):
  - every D the brute force achieves is a survivor of C (0 missing in every case);
  - the two sets are in fact equal (133, 39, 78, 2149, 1290, 1862, 2726, 3477, 2051, 490, 1963 values);
  - the brute-force minimum equals the published δ(N).

**Controls that must fail (all failed as required; `logs/controls_fail_286_295.txt`):**
- **Wrong claims slightly too large: the true optimum must beat them.**

  | control | result |
  |---|---|
  | C at N = 291 given δ(290) | below = 1 |
  | C at N = 293 given δ(292) | below = 2 |
  | C at N = 295 given δ(294) | below = 1 |
  | C at N = 291 with numerator + 1 | below = 1, at = 0 |
  | C at N = 295 with claim × 1.01 | below = 1, at = 0 |
  | C at N = 286 with claim × 1.01 | below = 1, at = 0 |
  | A at N = 293 with claim × 2 | SMALLER_THAN_CLAIM |
  | A at N = 291 given δ(290) | SMALLER_THAN_CLAIM |
  | B at N = 291 given δ(290) | below_claim = 1 |

- **Wrong claim slightly too small:** C at N = 293 with numerator − 1 gives at = 0, and the smallest survivor lies above the claim. A value too small cannot be confirmed.
- **Broken filters, selected by a runtime argument of `delta311c`:**
  - `shift` adds 1 to every residue of the largest restricted prime. It disagrees at all 5 tested N: no survivor at 286 and 295, a spurious survivor below the claim at 289 and 293, and the optimum lost at 291. At N = 33 against the brute force, it misses all 2149 achievable values.
  - `skipN` omits n = N from the residue sets. It disagrees at N = 291, 293 and 295, where the witness uses N. It still agrees at N = 286 and 289, which is correct: there the optimum uses no element above 284, and at 289 the true D is ≡ 0 mod 17. At N = 45 the mutant is equivalent to the correct program, since 45 is not in any top layer, and it agrees with brute force, as it should.

### 2.5 Sanity checks on the sequence

From `logs/check_sequence_286_295.txt`:
- **Non-increasing.** Taken together with the 233–285 values confirmed in the earlier round, δ is non-increasing through N = 233…295.
  - Equalities: δ(285) = δ(286) = … = δ(290) (and = δ(284)), δ(291) = δ(292), δ(293) = δ(294).
  - Strict drops: at 291 (factor 1.5890), 293 (factor 1.8557) and 295 (factor 3.9404).
- **Repeated values.** The witness for N = 286…290 lies in [1, 284], so it also works at N = 284. Its value equals the confirmed δ(284), as it must if both rounds are right. The witnesses for 292 and 294 are those of 291 and 293.
- **Drops use N.** At each strict drop (291, 293, 295), the witness contains N itself, as it must.
- **Cross-N.** Agreement with the cross-N feasibility check of §2.3.

## 3. Discrepancies and remarks

- **No discrepancy found.** For every N = 286…295, four exhaustive residue searches find no D with 0 < |D| < claim·L. They are three separate implementations (the new program C and the earlier referee's programs A and B) plus C with a second selection rule for E. The claimed value is attained by the submitted witness and by an independently reconstructed one.
- **Sign.** At every N exactly one survivor has |D| = claim·L, with the claimed sign, so the side of 1 at the optimum is unique.
- **Margins.** The searches had little spare filtering: the expected number of random survivors in the 2× window was 0.36 to 2.05. All non-optimal survivors were decided and shown feasible.
- **Run history.** The sequential driver (`run_all_286_295.sh`) was stopped by the referee, by PID, during program B at N = 287, to let B run in two single-threaded streams (`run_B_rest_286_295.sh`). That B run finished normally, and its summary line was recorded by the second script. Nothing was lost or rerun.
- **Nothing left running.** No process started by this referee is still running on the server.

## 4. Files added

Code, in `problems/311/review/referee/`:
- `delta311c.cpp`: program C.
- `check_286_295.py`: witness, integer and sequence checks.
- `compare_c_brute_286_295.py`: C against brute force.
- `claimed_values_286_295.txt`: input values parsed from the claims table.
- Drivers: `run_all_286_295.sh`, `run_B_rest_286_295.sh`, `run_A_all_286_295.sh`, `compare_286_295.sh`.

Logs, in `logs/`, one file per kind, with the per-N logs concatenated:
- `progC_ratio_286_295.log`, `progC_prime_286_295.log`, `progA_286_295.log`, `progA_all_survivors_286_295.log`, `progB_286_295.log`;
- `summaries_286_295.txt`, `cross_implementation_286_295.txt`, `monotone_286_295.txt`;
- `controls_pass_286_295.log`, `controls_fail_286_295.txt`, `brute_compare_286_295.txt`;
- `witness_check_submitted_286_295.txt`, `witness_check_own_286_295.txt`, `own_witnesses_286_295.txt`, `check_sequence_286_295.txt`;
- `phases_286_295.txt`: timestamps.

OVERALL: NO REFUTATION FOUND
