# Referee report: Erdős problem 1108 (ii), sums of distinct factorials with largest index 33 to 36

Independent check, written without looking at how the claim was obtained. Everything below was designed, coded and run by the referee; the only input taken from the claim is `../claims.md`.

**Verdict: no refutation found.** For each N = 33, 34, 35, 36, the referee's own search finds no powerful element of A(N). Its count of elements with no prime p ≤ P(N) dividing them exactly once agrees with claim (b) number by number for all four N (C = 253 014 775, 485 916 380, 934 356 570, 1 798 747 794), and so does B(N). The same program agrees with a PARI brute force that factors every element, for every N ≤ 24 in six parameter settings. Run for every N ≤ 32, it recovers exactly the 26 published values. Three deliberately broken variants fail these controls, as they should.

## 1. Setting

For N ≥ 1 and an index t ∈ [0, 2^(N−1)), let T(t) = { j ∈ [1, N−1] : bit j−1 of t is 1 } and m(t) = N! + Σ_{j∈T(t)} j!. Then A(N) = { m(t) }, with 2^(N−1) elements. Let S(N) = Σ_{n=1}^{N} n!, so m(t) ≤ S(N). B(N) is the least integer with B(N)^5 > S(N), computed exactly as ⌊S(N)^(1/5)⌋ + 1 with GMP (both B^5 > S and (B−1)^5 ≤ S are asserted), and P(N) = max(B(N), 50). All primes p ≤ P(N) are sieved exactly.

## 2. Method

### 2.1 The reduction (proof)

**Lemma.** Let 1 ≤ m < P^5. Put s = Π_{p ≤ P} p^{v_p(m)} and b = m/s. Then m is powerful if and only if
(i) no prime p ≤ P has v_p(m) = 1, and
(ii) b = 1, or b is a perfect square, or b is a perfect cube.

*Proof.* If (i) and (ii) hold, s is powerful by (i), b is powerful (1, squares and cubes are powerful), and gcd(s, b) = 1, so m = s·b is powerful. Conversely let m be powerful. Then (i) is clear and b is powerful with every prime factor > P. Write b = Π q_i^{e_i}, e_i ≥ 2. Suppose b is neither 1, a square nor a cube. Not a square: some e_i is odd, so e_i ≥ 3. If b has another prime factor q_j, then b ≥ q_i^3 q_j^2 > P^5. If b = q^e is a prime power, e is odd and not a multiple of 3, so e ≥ 5 and b > P^5. Both contradict b ≤ m < P^5. ∎

Since m(t) ≤ S(N) < B(N)^5 ≤ P(N)^5, the lemma applies to every element of A(N) with P = P(N). So it suffices, for every index t, to (a) decide whether some p ≤ P has v_p(m) = 1 ("t is killed"), and (b) for every survivor, compute s exactly and test b. The number of survivors is, by definition, the count C(N) of claim (b).

### 2.2 The algorithm

The N−1 free positions are split into L = {1, …, a} (the low a bits of t, called l) and R = {a+1, …, N−1} (the high bits, called r), t = l + 2^a·r. Write Λ(l) = Σ_{j∈T, j ≤ a} j! (an exact 64-bit integer for a ≤ 20) and ρ(r) = N! + Σ_{j∈T, j > a} j!, so m = Λ(l) + ρ(r). Every prime p ≤ P is handled by exactly one of three mechanisms.

**(A) Primes with 2p ≤ a+1 (p = 2, 3, 5, 7 in the big runs).** For j ≥ 2p we have p² | j!, and every position in R, and N itself, is ≥ a+1 ≥ 2p. Hence m ≡ Λ(l) (mod p²): whether p exactly divides m depends on l only. These l ("dead") are computed exactly and killed in every block. The other l are "alive" (about 40 % of them). The program also asserts that the dead set depends only on the lowest 2·7−1 = 13 bits, as it must.

**(B) Small primes, 11 ≤ p ≤ 16384.** For each such p, every alive l is stored once, in bucket u = Λ(l) mod p, together with q = ⌊(Λ(l) mod p²)/p⌋. For a block r, let c = ρ(r) mod p² and write (−c) mod p² = u* + p·q*. Then p | m ⟺ u = u*, and p² | m ⟺ (u, q) = (u*, q*). Scanning bucket u* therefore yields exactly the alive l with p | m: those with q ≠ q* are killed (v_p = 1), those with q = q* are recorded as "p² divides m(t)".

**(C) Large primes, 16384 < p ≤ P: meet in the middle.** For each p, a hash table holds every alive l once, keyed by Λ(l) mod p (linear probing, no deletions, no wrap-around; a 15-bit tag is only a filter, every candidate is re-verified by recomputing Λ(l) mod p exactly). All 2^(N−1−a) patterns r are enumerated; for each, the target v = (−ρ(r)) mod p is probed from its home slot to the first empty slot, which returns every alive l with p | m(l, r). For each such pair, m mod p² = (Λ(l) + ρ(r)) mod p² is computed exactly (p² < 2^56): non-zero kills t (atomic OR into a bitmap of 2^(N−1) bits), zero records (t, p).

**(D) Survivors.** Block by block, every t not killed by (A), (B) or (C) is a survivor. Its value m is formed exactly with GMP; all powers of 2, 3, 5, 7 are removed by trial division; then all powers of each prime recorded for t in (B) and (C) are removed (each must have exponent ≥ 2, which is checked). The remainder b is tested: b = 1, `mpz_perfect_square_p`, and an exact cube test (`mpz_root` with exactness flag, behind a filter by cubic residues mod 7, 9, 13, 19 and 37 that only discards non-cubes). A positive answer is printed as FOUND, with the value recomputed from the index.

### 2.3 Why the search misses nothing (proof)

*Kills are sound.* A bit is set only after computing m mod p² exactly and finding p | m, p² ∤ m: in (A) from the exact integer Λ(l), in (B) from (u, q) ≠ (u*, q*) in bucket u*, in (C) from the explicit residue. So a killed m is not powerful.

*Survivors are tested exactly.* Let t survive and let p ≤ P divide m(t). If p ≤ 7 it is removed by trial division. If p is small, l is alive (dead l never survive), so l sits in bucket Λ(l) mod p = u* of p's list and the scan of that bucket meets it; since t was not killed, q = q* and (t, p) was recorded. If p is large, l is in p's table; under linear probing without deletion every slot from an entry's home slot to the entry itself is occupied, so the probe for v = Λ(l) mod p, which starts at home(v) = home of that entry and stops only at an empty slot, reaches it; equal residues have equal tags and the verification is exact; all r are enumerated; since t was not killed, p² | m and (t, p) was recorded. Hence after the divisions b = m/s with s exactly the P-smooth part of m, and the lemma decides powerfulness. So FOUND ⟺ powerful, and the number of survivors equals C(N).

*Implementation guards.* A hash-table overflow aborts the run (never happened). Exponents of removed primes must be ≥ 2. Duplicate records abort the run. Any failed internal check below increments a `bugs` counter that is printed in every summary line.

### 2.4 Checks built into every run

- **Sampled kill verification.** Every 65 536th kill from (C) and from (B) per thread, and at least every 256th "p² | m" record, is re-checked from the index alone with GMP (rebuild m from T(t), test p | m and p² | m). In the small-N validation this is done for every kill and record (`verify=0`).
- **Deep survivor check.** One survivor in 2^22 per thread (every survivor in the validation, `full=1`) is checked against all primes p ≤ P: no p ≤ P has v_p(m) = 1, and the cofactor b has no prime factor ≤ P. This tests completeness of the recorded divisors directly.
- **End-to-end random check.** After the run, 256 pseudo-random indices are drawn; for each, m is rebuilt from the index and "is there a p ≤ P with v_p(m) = 1" is decided by trial division over all primes ≤ P, and compared with the final bitmap. This checks kills and survivors, including the index bookkeeping, from scratch.
- The value used in (D) (ρ(r) + Λ(l)) is compared with the value rebuilt from the index for every deep-checked survivor.

## 3. Controls

### 3.1 The 26 published values (`code/published.gp`, output in `logs/validation/published.log`)

For each of the 26 pairs (value, index set) given in the claims file, PARI checks that the sum of j! over the index set equals the stated value, that the index set is strictly increasing, and that the value is powerful (all exponents ≥ 2 in `factor`, and `ispowerful`). All 26 pass and the values are distinct (`PUB_ALL_OK 1 count=26 distinct=26`). Factorisations, for the record: 1; 2^3; 3^2; 5^2; 3^3; 2^5; 11^2; 2^7; 2^4·3^2; 3^6; 29^2; 2^5·3^3; 71^2; 2^6·3^4; 2^3·71^2; 3^5·13^2; 3^2·71^2; 3^3·41^2; 2^7·19^2; 5^2·43^2; 3^4·67^2; 5^2·127^2; 3^6·71^2; 2^9·293^2; 3^3·11^2·1381^2; 3^2·394631^2.

### 3.2 Brute force (`code/brute.gp`, `code/brute_chunk.gp`, outputs in `logs/brute/`)

For every N ≤ 24, PARI `factor` was applied to every element of A(N) (2^24 − 1 ≈ 1.68·10^7 factorisations in total; N = 23 and 24 split into 4 and 6 index ranges). From the full factorisation it records C(N) (no p ≤ P(N) with exponent exactly 1) and every powerful element. For N ≤ 20 every element is below 2^64, where PARI's primality test is proven correct; for 21 ≤ N ≤ 24 PARI relies on BPSW for factors above 2^64, for which no counterexample is known. Wall times: N = 20, 80 s; N = 22, 535 s; N = 24, 6 × 553 s.

Brute-force C(N), N = 1…24: 1, 0, 2, 3, 5, 9, 16, 32, 62, 127, 257, 511, 878, 1593, 2915, 5252, 9664, 17963, 33322, 62041, 115870, 216628, 406970, 767047. Powerful elements found: exactly the 26 published values, each at its stated N and index set.

### 3.3 Search against brute force, N = 1…24 (`code/run_validate.sh`, `logs/validation/val_b0_1_24.log`, `cmp_b0.txt`)

Each N was run in six configurations (four for N ≤ 3), chosen so that every mechanism is exercised alone and in combination: default (a = min(17, ⌊N/2⌋+1), lists up to 16384); `ps=0` (every prime not handled by (A) through the meet-in-the-middle); `ps=0 lonly=0` (every prime, including 2, 3, 5, 7, through the meet-in-the-middle, no dead mask); `lonly=0` (every prime up to 16384 through lists); `ps=0 a=3` (very unbalanced split); `ps=20 a=min(N−1, 20)` (almost no R side). All runs used `full=1 verify=0`: every kill and every record re-verified from the index, every survivor deep-checked against all p ≤ P.

Result: 138 of 138 runs agree with the brute force on C(N) and on the exact set of powerful elements (index and value). Across these runs, 128 388 931 kill/record events were re-verified with GMP, 9 847 002 survivors were deep-checked and 35 328 end-to-end random samples (7 940 of them survivors) were compared; `bugs=0` in every run.

### 3.4 Recovery of the published values for every N ≤ 32 (`code/check_published.py`)

The search was run for N = 25…32 in two configurations each (default, and `ps=0` with a = ⌊N/2⌋−1, i.e. all primes above 7 through the meet-in-the-middle with a different split; N = 24 was run the same way); `logs/validation/mid_24_32.log`. Over all 156 runs with N ≤ 32 (the 138 of §3.3 and these 18), the FOUND lines for each N are exactly the published values whose largest index is N, with the stated index sets (`runs_checked=156 N_covered=32 ALL_EQUAL_PUBLISHED=1`). Nothing is found for N = 12, 14 and 16…32. The two configurations give the same C(N) for every N = 24…32 (N = 24 also equals the brute force):

| N | 24 | 25 | 26 | 27 | 28 | 29 | 30 | 31 | 32 |
|---|---|---|---|---|---|---|---|---|---|
| C(N) | 767 047 | 1 446 975 | 2 741 320 | 5 204 876 | 9 901 664 | 18 876 206 | 36 030 310 | 68 886 207 | 131 944 267 |

### 3.5 Deliberately broken variants (`-DBREAK=1,2,3`; `logs/validation/val_b{1,2,3}_1_20.log`, `cmp_b{1,2,3}.txt`)

Each variant was run through the same six configurations for N = 1…20 (114 runs) and compared with the brute force.

- **BREAK=1, no p² test** (kill whenever p | m, in all three mechanisms). Fails 106 of 114 runs; the 8 passing runs are N = 1 and 2, where no element has a square factor to mishandle. It loses the published values (for N = 8 it finds none of the six) and undercounts C(N) (N = 20: 21 495 instead of 62 041).
- **BREAK=2, probe stops at the first match** (the meet-in-the-middle misses repeated residues). Fails 67 of 114 runs. It passes only where the meet-in-the-middle is not used (all primes in lists: 40 runs) or the instance is tiny (N ≤ 6 with the near-empty R side, and N = 1, 2). It overcounts C(N) (N = 20, `ps=0 lonly=0`: 430 861 instead of 62 041) and loses published values (N = 8, `ps=0 lonly=0`: 3 of 6).
- **BREAK=3, last entry of every list bucket dropped.** Fails 55 of 114 runs. It passes only where no list primes are used (`ps=0`: 57 runs) and for N = 1. N = 20 default: 86 606 instead of 62 041.

In every failing run the variant's own `bugs` counter is also non-zero (the deep check or the end-to-end check catches it without the brute force), so the built-in checks used in the big runs do detect these kinds of error.

### 3.6 Earlier builds

The program went through three earlier builds (speed-ups of the probe loop; then sampled verification of list kills; then the bitmap write-back and the end-to-end random check). Each was validated against the brute force in the same way, with the same outcome, and the build before the final one gave the same C(N) for N = 24…32. Their logs are in `logs/superseded/` and the source of the last one in `code/superseded/`. All numbers in this report come from the final build `code/ref1108.cpp`.

## 4. Results for N = 33, 34, 35, 36

Final build, default parameters (`code/run_main.sh`): lists for 11 ≤ p ≤ 16384, meet-in-the-middle above, P = P(N). N = 33 and 34 ran on 6 threads, N = 35 and 36 on 8, all at nice 19.

| N | B(N) = P(N) | primes ≤ P | a | C(N), this search | C(N), claimed | agree | powerful elements found | wall time | peak memory |
|---|---|---|---|---|---|---|---|---|---|
| 33 | 24 570 421 | 1 540 716 | 16 | 253 014 775 | 253 014 775 | yes | 0 | 104 s | 0.85 GB |
| 34 | 49 731 132 | 2 985 923 | 16 | 485 916 380 | 485 916 380 | yes | 0 | 270 s | 1.39 GB |
| 35 | 101 243 366 | 5 828 888 | 17 | 934 356 570 | 934 356 570 | yes | 0 | 518 s | 2.65 GB |
| 36 | 207 279 310 | 11 459 525 | 17 | 1 798 747 794 | 1 798 747 794 | yes | 0 | 1 442 s | 4.80 GB |

The B(N) values also equal the claimed ones. For every survivor of every N the cofactor b was greater than 1 and neither a square nor a cube (`cof1=0 square=0 cube=0`, `other` = C(N)), so by the lemma no element of A(33), …, A(36) is powerful.

Internal checks of the same runs (counts are events, so one index can be killed by several primes):

| N | meet-in-the-middle pairs with p dividing m | of which records (p² dividing m) | list kills | events re-verified from the index | survivors deep-checked | end-to-end samples (survivors among them) | mismatches | bugs |
|---|---|---|---|---|---|---|---|---|
| 33 | 953 148 330 | 9 775 | 2 257 021 499 | 300 146 | 65 | 256 (14) | 0 | 0 |
| 34 | 2 044 296 941 | 19 363 | 4 514 050 789 | 602 580 | 119 | 256 (25) | 0 | 0 |
| 35 | 4 355 936 501 | 39 030 | 9 028 088 604 | 1 115 861 | 228 | 256 (16) | 0 | 0 |
| 36 | 9 230 297 074 | 78 085 | 18 056 315 259 | 2 239 437 | 434 | 256 (11) | 0 | 0 |

The dead mask (A) removed 39 600 of 65 536 low patterns for a = 16 and 79 200 of 131 072 for a = 17 before the other mechanisms ran. Total wall time of the four big runs: about 39 minutes.

**Disagreements with the claim: none.** No powerful element was found, so there is no value, index set or factorisation to report.

## 5. Files

Paths relative to this folder.

- `code/ref1108.cpp`: the search (final build; all reported results). Build: `g++ -O3 -march=native -std=c++17 -DBREAK=k -o ref1108_bk ref1108.cpp -lgmp -pthread`, k = 0 for the real search, 1–3 for the broken variants.
- `code/published.gp`: check of the 26 published values. `code/brute.gp`, `code/brute_chunk.gp`: brute force with PARI `factor`.
- `code/compare.py`: compares search output with the brute force; `code/check_published.py`: compares FOUND lines for N ≤ 32 with the published list.
- `code/run_validate.sh`, `code/run_mid.sh`, `code/run_main.sh`: the exact command lines used.
- `code/superseded/ref1108_buildC.cpp`: the build before the final one (see §3.6).
- `logs/brute/`: brute force outputs. `logs/validation/`: validation, broken variants and N = 24…32 runs of the final build. `logs/main/`: the four big runs (`main_N.log` holds the FOUND lines, if any, and the SUMMARY line; `main_N.err` holds progress and resource usage). `logs/superseded/`: logs of earlier builds.

## 6. Limits of this check

- **What carries the conclusion.** (1) The lemma of §2.1, proved above. (2) The program implementing §2.2 as argued in §2.3; this rests on code review by its author and on the controls of §3, not on a formal proof of the code. (3) GMP, the compiler and the hardware behaving correctly.
- **Controls versus the big runs.** The exhaustive comparison with an independent brute force stops at N = 24, and the recovery of published values at N = 32. For N = 33…36 the in-run checks are sampled: 1 in 65 536 kills and at least 1 in 256 records re-verified from the index, about 1 in 4·10^6 survivors deep-checked against every prime ≤ P, and 256 end-to-end random indices per N. A bug that only appears at large N and in a tiny fraction of indices would not necessarily be caught by these samples. The exact agreement of C(N) with the independently claimed counts for all four N is the strongest evidence against such a bug: a lost or spurious kill changes C(N). A missed "p² | m" record would not change C(N); it is guarded by the deep checks and by the fact that records and kills come out of the same enumeration (a pair (t, p) with p | m is found first and only then classified by m mod p²), and kills outnumber records by about 10^5 to 1.
- **Shared assumptions with the claim.** The claim's definition of P(N) suggests that its search uses the same fifth-root cofactor bound. If both shared a conceptual error in that reduction, the C(N) agreement would not reveal it. The reduction is proved in §2.1, and for N ≤ 24 its consequences (C(N) and the powerful elements) agree with a brute force that factors every element and does not use it.
- **Brute force.** PARI's `factor` is unconditionally correct below 2^64 (N ≤ 20); for N = 21…24 it relies on BPSW for factors above 2^64. This affects only the control, not the N = 33…36 result.
- **Scope.** Only A(33), …, A(36) were searched beyond the controls. The "hence" in claim (a) also needs: every element of A with largest index ≥ 37 is at least 37!, and every element with largest index ≤ 36 is at most S(36) < 37! (since S(n) < (n+1)! by induction); together with §3.4 (exactly the 26 published values for N ≤ 32, found by this search) this gives the second sentence of claim (a).
- **Timing.** Wall times are on a shared server running other jobs, at nice 19; they are indicative only.

OVERALL: NO REFUTATION FOUND
Reason: an independent search, validated against a brute force for N ≤ 24 and the 26 published values for N ≤ 32, finds no powerful element of A(33)…A(36), and its counts C(N) equal the claimed ones exactly.
