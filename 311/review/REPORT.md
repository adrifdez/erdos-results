# Blind referee report: Erdős #311, δ(N) for N = 221…232

Written 2026-12-31 by an AI referee (Claude, Anthropic). No human has reviewed it. The referee was not told how the claims were produced and read only `review/claims.md`, `review/data/witnesses.txt` and `notes/novelty_open.md`. All computation ran on a separate compute server.

δ(N) = min over A ⊆ {1..N} of |1 − Σ_{n∈A} 1/n|, over the nonzero values. Write L = lcm(1..N) and D(A) = Σ_{n∈A} L/n − L, so δ(N) = min |D|/L over D ≠ 0.

## 1. Results per N

| N | witness (exact check) | own search: lower bound | own search: value attained | status |
|---|---|---|---|---|
| 221 | OK, 58 elements, S < 1 | no D with 0 < \|D\| < claim·L passes (programs A and B) | yes, D = −claim·L, own witness | CONFIRMED |
| 222 | OK, 56 elements, S < 1 | same | yes | CONFIRMED |
| 223 | OK, 56 elements, S < 1 | same | yes | CONFIRMED |
| 224 | OK, 56 elements, S < 1 | same | yes | CONFIRMED |
| 225 | OK, 56 elements, S < 1 | same | yes | CONFIRMED |
| 226 | OK, 56 elements, S < 1 | same | yes | CONFIRMED |
| 227 | OK, 61 elements, S > 1 | same | yes, D = +claim·L, own witness | CONFIRMED |
| 228 | OK, 61 elements, S > 1 | same | yes | CONFIRMED |
| 229 | OK, 61 elements, S > 1 | same | yes | CONFIRMED |
| 230 | OK, 61 elements, S > 1 | same | yes | CONFIRMED |
| 231 | OK, 61 elements, S > 1 | same | yes | CONFIRMED |
| 232 | OK, 61 elements, S > 1 | same | yes | CONFIRMED |

Witness check (`check_witnesses.py`, exact `Fraction` arithmetic): elements distinct and in [1, N], |1 − S| equal to the claimed fraction, and the side of 1 matches the table, for all 12 lines.

Search details (window |D| ≤ 2·claim·L; D values are signed, D > 0 means S > 1):

| N | exact candidates in window (program A, before filters) | survivors of all residue filters | the minimum survivor |
|---|---|---|---|
| 221, 222 | 9 030 | 1 | D = −38218675328891891960885395092028874529570980193983794 = −claim·L |
| 223, 224, 225 | 18 115 | 1 | D = −8522764598342891907277443105522439020094328583258386062 = −claim·L |
| 226 | 319 142 | 3 (claim·L, then 1.34× and 1.67× claim·L) | D = −8522764598342891907277443105522439020094328583258386062 = −claim·L |
| 227, 228 | 149 743 | 1 | D = +453929578798486728237175195987982536249575193155182576760 = +claim·L |
| 229…232 | 299 687 | 1 | D = +103949873544853460766313119881248000801152719232536810078040 = +claim·L |

In each case the minimum survivor is exactly the claimed value, and the search reconstructs an explicit set attaining it, which is then checked by an exact sum. No survivor lies strictly below claim·L, and each N has exactly one survivor at |D| = claim·L, so the sign of 1 − S at the optimum is unique. One run takes about 7 s per N on 5–6 threads.

## 2. Method

**Lemma (top layer).** Let p be prime and p^k ≤ N < p^{k+1}, and let T_p = {n ≤ N : v_p(n) = k}. Then D(A) ≡ Σ_{n ∈ A∩T_p} L/n (mod p), because p | L and v_p(L/n) = k − v_p(n) ≥ 1 whenever v_p(n) < k. So D mod p lies in R_p, the set of subset sums mod p of {L/n : n ∈ T_p} = {(L/p^k)·m^{-1} : m ≤ N/p^k}. For 197 ≤ N ≤ 232, R_p ≠ Z/p exactly for p = 5 (T = {125}, 2 residues), 11 ({121}), 13 ({169}) and every prime p ≥ 37 (at most 6 multiples). 2, 3, 7, 17…31 are unrestricted. This is a necessary condition only; it needs no assumption about the prime factorisation of n.

**Stage 1, which proves the lower bound.** List every integer D with 0 < |D| ≤ W = 2·claim·L such that D mod p ∈ R_p for every restricted prime p. Choose a subset E of the restricted primes whose product Q_E exceeds 4W. Each tuple (r_p)_{p∈E} then determines at most one D in the window, namely the centred CRT value. A meet-in-the-middle search over the two halves of E finds every tuple whose CRT value lies in [−W, W], and the other restricted primes filter the hits. Nothing else is assumed, so the bound depends only on the lemma and on a complete enumeration. It was written twice, independently:

- **Program A** (`delta311.cpp`, C++ with GMP). CRT fractions are stored as 128-bit fixed-point numbers, with the floor error bounded by |E|·2^-128 and covered by an explicit margin. Every hit is recomputed in exact GMP arithmetic. E is chosen greedily by filtering power per enumerated bit, with a budget of 44 bits.
- **Program B** (`stage1_exact.py`, Python). It uses exact big-integer CRT values and exact interval searches in a sorted list, with no fixed point. It recomputes each R_p directly from L // (p^k·m) mod p and asserts agreement with the closed form. E is chosen by a different rule: ranked by p/|R_p|, with a 40-bit budget.

**Stage 2, which shows the value is attained (program A).** Survivors are taken in increasing |D|. For each, an exact search looks for A with Σ L/n = L + D. Primes are processed from N down to 13. At prime p (power p^k), the search takes every subset of {n ≤ N : P(n) = p} whose contribution matches the current target mod p^k, then divides by p^k. A pruning bound uses Σ_{A∩U} 1/n ≤ 1 + D/L. At the bottom it looks the target up in a bitmap of all subset sums of the 11-smooth numbers ≤ N (units L_11 = 7 683 984 000). A hit becomes an explicit set through prefix bitmaps of the 7-smooth part, and the set is re-verified exactly. If a survivor below the first feasible one existed, Stage 2 would have to prove it infeasible exhaustively. None existed in the claimed range.

## 3. Validation

1. **Published values.** Program A reproduces every published value exactly as its minimum, with an explicit witness: N = 26…50 (/report/311), 61…66 (fqh6fc) and 197…220 (nxsy3x). That is 55 of 55, with signs matching (checked: 197, 201, 211, 213, 214, 220 on the S < 1 side; 202, 205, 212 on the S > 1 side). Logs: `logs/pub_*.log`, `logs/pub_summary.txt`.
2. **Brute force** (`brute311.cpp`: plain meet-in-the-middle over all 2^N subsets, split into odd and even n, no number theory). It gives δ(26), δ(30) and δ(32) equal to the published values. For N = 26, 30, 33, 37, 40, 43, 45, 46, 48 and 50, it lists **every** achievable D with |D| ≤ 1000·δ(N)·L (between 490 and 3 477 values per N). The list is **identical** to the set of D that program A finds feasible with the same window, and Stage 1 dropped no achievable D (`logs/compare_summary.txt`).
3. **Two implementations.** Programs A and B produce identical survivor lists for every N = 221…232 at window 2× (`logs/cross_implementation_2x.txt`), and for N = 221, 226 and 227 at window 20×, with 11, 43 and 22 survivors (`logs/cross_implementation_wide.txt`).
4. **Wide windows and monotonicity.** At 20×, every survivor at N = 221, 226 and 227 is feasible. Every feasible D at N = 221, multiplied by 223, is feasible at N = 226. Every feasible D at N = 226, multiplied by 227, that lies inside the 227 window is feasible at N = 227. None is missing (`logs/monotone_summary.txt`).
5. **Other parameters.** At N = 221 and N = 227, program A gives the same result with an enumeration budget of 36 or 50 bits, and with the bitmap moved down to the 7-smooth numbers, which makes 11 a search level mod 121 (`logs/controls_summary.txt`).
6. **Broken variants must fail, and they do:**
   - Witness with one element changed (N = 227, 10 → 11) and claim numerator changed: the checker reports both (`logs/witness_check_broken_controls.txt`).
   - Wrong claimed values given to program A. Claim × 2 at N = 221 and 227 gives SMALLER_THAN_CLAIM. Claim / 2 at N = 227 gives LARGER_THAN_CLAIM. Using δ(226) at N = 227 gives SMALLER_THAN_CLAIM. Numerator + 1 at N = 221 gives SMALLER_THAN_CLAIM. Program B with claim × 2 reports below_claim = 1 at N = 221 and 227.
   - One-line mutants (`mutants/`), run on N = 201, 213, 220, 221 and 227:
     - Wrong top-layer base: fails 5 of 5.
     - Fixed-point window quartered: fails 5 of 5.
     - Program B with multiplier 1 dropped from every top layer: fails 5 of 5 (at_claim = 0).
     - 125 removed from the bitmap: fails at 213, 220 and 221, and still matches at 201 and 227. That is expected, because the optimal D there is ≡ 0 mod 5, so 125 ∉ A (`logs/mutants_summary.txt`).
   - The last mutant also exercised the exhaustive branch of Stage 2. At N = 213 it proved the true optimum infeasible without 125 (the whole run took 26 s) and moved on to a larger feasible D.

## 4. Discrepancies and remarks

- **No discrepancy found.** Every claimed value is attained by the submitted witness and by an independently found witness. No D with 0 < |D| < claim·L survives the residue conditions at any N = 221…232, in either implementation.
- The own witnesses differ from the submitted ones for N = 221–226 (57 elements, same value). For N = 227–232 they coincide with the submitted ones.
- The submitted witnesses for N = 228–231 are the N = 227 set (largest element 227). That is consistent with δ being constant on 227–232.
- δ(221) = δ(220) (the nxsy3x value), and the drop at N = 227 goes from δ(226) to a value about 4.26 times smaller. Both are consistent with the cross-N checks in §3.4.
- Not checked: nothing in the claimed range was left out.

## 5. Files

Source, in `problems/311/review/referee/`:
- `delta311.cpp`: program A.
- `stage1_exact.py`: program B.
- `brute311.cpp`: brute force.
- `check_witnesses.py`, `compare_lists.py`, `monotone_check.py`, `explore.py`: checking and exploration scripts.
- `run_*.sh`: drivers.
- `mutants/`: the broken variants.
- `claimed_values.txt`, `published_values.txt`: input values.

Logs, in `logs/`:
- `claim_*.log`: program A on N = 221…232.
- `exact_*.log`: program B on the same N.
- `pub_*.log`: published-value validation.
- `wide_*`: the 20× window runs.
- `*_summary.txt`: summaries.
- `own_witnesses.txt`: the witnesses found by the search.

Verdict of the first round (N = 221–232): no refutation found; all twelve rows confirmed by both programs. The single OVERALL line now sits at the end of section 6.

## 6. Second round: N = 233…285

Written 2026-12-31, between 15:15 and 16:05 UTC on the server clock, under the same rules as before. Inputs, read only: `review/claims_233_285.md` and `review/data/witnesses_233_285.txt`. The claimed values come from the table in `claims_233_285.md`, parsed into `claimed_values_233_285.txt`.

### 6.1 Witnesses

All 53 witnesses pass the exact `Fraction` check (`check_witnesses.py`):
- elements distinct and in [1, N];
- |1 − S| equal to the claimed fraction;
- side of 1 equal to the claimed sign.

They have 58 to 81 elements. Log: `logs/witness_check_233_285.txt`.

### 6.2 Changes to the programs (and why)

The structure changes in this range: 242 = 2·11², 243 = 3⁵ (3 becomes a restricted prime), 247 = 13·19, 250 = 2·5³ and 256 = 2⁸. With the 8·10⁹ bitmap limit, for N ≥ 243 the bottom bitmap of program A drops to the 7-smooth numbers (L_7 = 190 512 000, and 381 024 000 from N = 256), and 11 becomes a search level mod 121. Two changes followed:

- **Program A, choice of the reconstruction level.** The prefix bitmaps now use the largest p ≤ bitmap prime with L_p ≤ 4·10⁸ and at most 6 GB in total. The old fixed 7·10⁷ would have made 7 a search level with 26 elements, over the 24 limit.
- **Program A, adaptive enumeration.** After the 44-bit budget, the program keeps moving primes from the filter set into the enumerated set, in the same per-bit order, while the expected number of window hits exceeds 2²⁴, up to 52 bits. Without this, N = 285 (window 257 bits against an enumerated modulus of 268 bits) produced about 10¹⁰ hits. That first run died without output; no other process was affected, and 142 GB were still free afterwards.
- **Program B, the same adaptive rule:** at most 2²² expected hits, with a cap of 46 bits.
  - Its default ranking (by p/|R_p|) still left billions of hits at N = 277, 283, 284 and 285.
  - Those four rows were rerun with an optional mode (`perbit`, cap 50 bits): ranking by filtering power per enumerated bit, halves balanced by bits, 48 bits used.
  - The other 49 rows use the default mode.
  - Any choice of enumerated set is complete, because the other restricted primes are applied as exact filters afterwards.
- **Regression with the modified program A:** N = 221–232 reproduce all 12 confirmed values (`logs/regclaim_summary.txt`), and the published 26–50, 61–66 and 197–220 reproduce 55 of 55 (`logs/regpub_summary.txt`).

### 6.3 Results per N (window |D| ≤ 2·claim·L, both programs on every row)

| N | A enumerated bits | A exact candidates in 2x window | A survivors of all filters | A minimum | A own witness | B (below claim, at claim) | A time |
|---|---|---|---|---|---|---|---|
| 233 | 42.00 | 5464615 | 5 | MATCHES_CLAIM (S>1) | yes, 61 elements | below=0, at=1 | 8.9 s |
| 234 | 42.00 | 5464615 | 5 | MATCHES_CLAIM (S>1) | yes, 61 elements | below=0, at=1 | 9.0 s |
| 235 | 42.00 | 920035 | 2 | MATCHES_CLAIM (S<1) | yes, 58 elements | below=0, at=1 | 7.7 s |
| 236 | 42.00 | 515687 | 2 | MATCHES_CLAIM (S<1) | yes, 59 elements | below=0, at=1 | 7.1 s |
| 237 | 43.00 | 621422 | 2 | MATCHES_CLAIM (S<1) | yes, 64 elements | below=0, at=1 | 8.4 s |
| 238 | 43.00 | 621422 | 2 | MATCHES_CLAIM (S<1) | yes, 64 elements | below=0, at=1 | 8.0 s |
| 239 | 44.00 | 198757 | 1 | MATCHES_CLAIM (S>1) | yes, 64 elements | below=0, at=1 | 8.3 s |
| 240 | 44.00 | 198757 | 1 | MATCHES_CLAIM (S>1) | yes, 64 elements | below=0, at=1 | 8.3 s |
| 241 | 42.00 | 1308848 | 1 | MATCHES_CLAIM (S<1) | yes, 64 elements | below=0, at=1 | 6.6 s |
| 242 | 44.00 | 339473 | 1 | MATCHES_CLAIM (S<1) | yes, 68 elements | below=0, at=1 | 7.7 s |
| 243 | 44.00 | 1018507 | 1 | MATCHES_CLAIM (S<1) | yes, 68 elements | below=0, at=1 | 4.0 s |
| 244 | 44.00 | 1018507 | 1 | MATCHES_CLAIM (S<1) | yes, 68 elements | below=0, at=1 | 3.8 s |
| 245 | 44.00 | 1018507 | 1 | MATCHES_CLAIM (S<1) | yes, 68 elements | below=0, at=1 | 4.1 s |
| 246 | 44.00 | 1018507 | 1 | MATCHES_CLAIM (S<1) | yes, 68 elements | below=0, at=1 | 3.9 s |
| 247 | 44.00 | 1018507 | 1 | MATCHES_CLAIM (S<1) | yes, 68 elements | below=0, at=1 | 4.0 s |
| 248 | 44.00 | 1018507 | 1 | MATCHES_CLAIM (S<1) | yes, 68 elements | below=0, at=1 | 3.8 s |
| 249 | 44.00 | 7309465 | 2 | MATCHES_CLAIM (S<1) | yes, 68 elements | below=0, at=1 | 6.0 s |
| 250 | 44.00 | 426707 | 1 | MATCHES_CLAIM (S>1) | yes, 72 elements | below=0, at=1 | 3.7 s |
| 251 | 44.00 | 3063484 | 1 | MATCHES_CLAIM (S>1) | yes, 72 elements | below=0, at=1 | 4.7 s |
| 252 | 44.00 | 3063484 | 1 | MATCHES_CLAIM (S>1) | yes, 72 elements | below=0, at=1 | 4.5 s |
| 253 | 44.00 | 3063484 | 1 | MATCHES_CLAIM (S>1) | yes, 73 elements | below=0, at=1 | 4.4 s |
| 254 | 44.00 | 3911432 | 1 | MATCHES_CLAIM (S>1) | yes, 63 elements | below=0, at=1 | 4.9 s |
| 255 | 44.00 | 3911432 | 1 | MATCHES_CLAIM (S>1) | yes, 63 elements | below=0, at=1 | 5.0 s |
| 256 | 44.00 | 7823890 | 2 | MATCHES_CLAIM (S>1) | yes, 63 elements | below=0, at=1 | 8.4 s |
| 257 | 47.00 | 2142334 | 3 | MATCHES_CLAIM (S<1) | yes, 65 elements | below=0, at=1 | 11.5 s |
| 258 | 44.00 | 8142589 | 1 | MATCHES_CLAIM (S>1) | yes, 68 elements | below=0, at=1 | 9.0 s |
| 259 | 44.00 | 8142589 | 1 | MATCHES_CLAIM (S>1) | yes, 68 elements | below=0, at=1 | 8.8 s |
| 260 | 44.00 | 8142589 | 1 | MATCHES_CLAIM (S>1) | yes, 68 elements | below=0, at=1 | 9.2 s |
| 261 | 44.00 | 8142589 | 1 | MATCHES_CLAIM (S>1) | yes, 68 elements | below=0, at=1 | 8.8 s |
| 262 | 47.00 | 5926436 | 2 | MATCHES_CLAIM (S>1) | yes, 68 elements | below=0, at=1 | 12.7 s |
| 263 | 44.00 | 13554213 | 1 | MATCHES_CLAIM (S>1) | yes, 75 elements | below=0, at=1 | 10.9 s |
| 264 | 44.00 | 13554213 | 1 | MATCHES_CLAIM (S>1) | yes, 75 elements | below=0, at=1 | 11.7 s |
| 265 | 44.00 | 13554213 | 2 | MATCHES_CLAIM (S>1) | yes, 74 elements | below=0, at=1 | 11.5 s |
| 266 | 44.00 | 13554213 | 2 | MATCHES_CLAIM (S>1) | yes, 73 elements | below=0, at=1 | 11.4 s |
| 267 | 47.00 | 2697584 | 3 | MATCHES_CLAIM (S>1) | yes, 65 elements | below=0, at=1 | 12.1 s |
| 268 | 44.00 | 7710994 | 1 | MATCHES_CLAIM (S<1) | yes, 77 elements | below=0, at=1 | 9.0 s |
| 269 | 47.00 | 3538146 | 2 | MATCHES_CLAIM (S>1) | yes, 82 elements | below=0, at=1 | 12.3 s |
| 270 | 47.00 | 3538146 | 2 | MATCHES_CLAIM (S>1) | yes, 82 elements | below=0, at=1 | 12.2 s |
| 271 | 47.00 | 2808503 | 1 | MATCHES_CLAIM (S<1) | yes, 81 elements | below=0, at=1 | 11.9 s |
| 272 | 47.00 | 2808503 | 1 | MATCHES_CLAIM (S<1) | yes, 81 elements | below=0, at=1 | 11.9 s |
| 273 | 47.00 | 2808503 | 1 | MATCHES_CLAIM (S<1) | yes, 81 elements | below=0, at=1 | 12.1 s |
| 274 | 47.00 | 8424565 | 1 | MATCHES_CLAIM (S<1) | yes, 81 elements | below=0, at=1 | 14.5 s |
| 275 | 47.00 | 8424565 | 1 | MATCHES_CLAIM (S<1) | yes, 81 elements | below=0, at=1 | 15.1 s |
| 276 | 47.00 | 8424565 | 1 | MATCHES_CLAIM (S<1) | yes, 81 elements | below=0, at=1 | 15.2 s |
| 277 | 49.00 | 11235401 | 2 | MATCHES_CLAIM (S<1) | yes, 81 elements | below=0, at=1 | 24.1 s |
| 278 | 46.00 | 16493150 | 1 | MATCHES_CLAIM (S>1) | yes, 71 elements | below=0, at=1 | 16.6 s |
| 279 | 46.00 | 16493150 | 1 | MATCHES_CLAIM (S>1) | yes, 70 elements | below=0, at=1 | 15.7 s |
| 280 | 46.00 | 16493150 | 1 | MATCHES_CLAIM (S>1) | yes, 70 elements | below=0, at=1 | 16.7 s |
| 281 | 51.00 | 1975926 | 1 | MATCHES_CLAIM (S>1) | yes, 70 elements | below=0, at=1 | 37.9 s |
| 282 | 51.00 | 1975926 | 1 | MATCHES_CLAIM (S>1) | yes, 70 elements | below=0, at=1 | 40.0 s |
| 283 | 51.00 | 3349503 | 2 | MATCHES_CLAIM (S<1) | yes, 74 elements | below=0, at=1 | 41.2 s |
| 284 | 51.00 | 1589724 | 1 | MATCHES_CLAIM (S<1) | yes, 67 elements | below=0, at=1 | 38.8 s |
| 285 | 51.00 | 1589724 | 1 | MATCHES_CLAIM (S<1) | yes, 67 elements | below=0, at=1 | 39.8 s |

Program A: in all 53 rows the smallest survivor is exactly claim·L. It is feasible at the first leaf, an explicit set is rebuilt and re-verified exactly, and the sign matches the claim. No survivor lies below claim·L. Own witnesses: `logs/own_witnesses_233_285.txt`, all 53 verified with `Fraction` (`logs/witness_check_own_233_285.txt`). They coincide with the submitted ones in 15 rows (233–236, 263–267, 272–277) and differ elsewhere, with the same value and side.

Program B: `below_claim=0, at_claim=1` in all 53 rows (logs `exact2a_*`, `exact2b_*`, `exact2c_279.log`, `exact2c_281.log`, `exact2d_277.log` and `exact2d_283.log`–`exact2d_285.log`).

Cross-implementation: the survivor lists of A and B are **identical in all 53 rows** (`logs/cross_implementation_233_285.txt`).

### 6.4 Comparison with the rows confirmed earlier (221…232)

- The claimed sequence δ(221) ≥ … ≥ δ(285) is non-increasing (`logs/sequence_check_221_285.txt`).
- δ(233) = δ(234) = δ(227…232), the value already confirmed. Both programs confirm it at 233 and 234: 5 survivors in the window, the smallest being claim·L.
- Strict drops occur at N = 235, 236, 237, 239, 241, 242, 250, 254, 257, 258, 263, 267, 268, 269, 271, 278, 283 and 284. The factors range from 1.11 (257) to 22.7 (278).
- **Cross-N check (program A, every survivor decided).** Every feasible D in the 2× window at N = 236, 256, 268 and 282, scaled by L(N+1)/L(N), is again feasible at N+1 whenever it falls inside that window. Nothing is missing, and no survivor was infeasible (`logs/monotone2_summary.txt`).
- Rerunning 221–232 with the modified program A gives the same results as in round 1.

### 6.5 Discrepancies

None. Every claimed value from 233 to 285 is attained by the submitted witness and by an independently found one. No D with 0 < |D| < claim·L passes the residue conditions in either program. Nothing in the range was left unchecked.

New files:
- `claimed_values_233_285.txt`: input values.
- `run_round2.sh`, `run_monotone2.sh`, `compare_round2.sh`, `table_round2.py`, `sequence_check.py`: drivers and checks for this round.
- `logs/claim2_*.log`: program A.
- `logs/exact2*_*.log`: program B.
- `logs/mono2_*.log`: the cross-N runs.

OVERALL: NO REFUTATION FOUND. Confirmed by my own exact search, with both programs A and B on every row: N = 221–285 (all 65 rows). Lower bound shown by two independent implementations, value attained by the submitted and by independently found witnesses.
