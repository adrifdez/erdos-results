# Referee report: finite computation for Erdős problem 983

Written by an AI referee (Claude, Anthropic; the version is listed in the submission) on 2026-12-28. No human has reviewed it. I read `review/claims.md`, `first/README.md`, `first/check983.py`, `first/compare983.py`, `first/row.sh`, `first/run.sh`, `second/README.md`, `second/m983.cpp`, `second/brute.py`, `second/assemble.py` and the data files. I did not read the project's internal notes or its history before finishing. All computation ran on the compute machine, at low priority on 8 cores, with at most 2 of my processes, each under 10 minutes. My code and logs are in `src/` (`*.cpp`, `*.py`, `logs/`).

Published copy: internal file names, paths and the model version are replaced by descriptions; nothing else is changed. The defects below are answered in the main README.

## Verdicts

| claim | verdict |
|---|---|
| 1 reduction | **confirmed** (proof below) |
| 2 values, n ≤ 120 (first) and the same values in second | **confirmed** |
| 2 second program, 121 ≤ n ≤ 141 | **not verified** beyond the witnesses (lower bounds); only one program supports the upper bounds there |
| 3 checker and its non-cut constraints | **confirmed** (proof and tests below), with defects 1–4 |
| 4 second program | **confirmed** by reading; its brute-force log agrees for n ≤ 24 |
| 5 comparisons | **confirmed** against the local data files; the A400042 file itself was not compared with OEIS (fetch refused, HTTP 403) |

No value was refuted. Nothing I ran disagrees with any published M_r(n).

## Claim 1 (reduction): confirmed

Call A ⊆ [n] *r-good* if every set S of at most r primes covers at most r elements of A.

1. *The problem's condition is "not r-good".* A list p_1, …, p_r is a set of at most r primes, and S covers the same elements of A as the list. Conversely, a set S of at most r primes can be written as a list of exactly r primes by padding with distinct primes larger than n. Such primes divide nothing in [n], so the covered elements do not change. This works whether or not the primes must be distinct, and whether S has fewer than r primes or contains primes larger than n. For r = 0 the list is empty, S = ∅, and only 1 is covered.
2. *Heredity.* If A is r-good and B ⊆ A, then B is r-good, because each count can only drop.
3. Hence there is an r-good A with |A| = k iff M_r(n) ≥ k: take k elements of a maximum good set. So "every A with |A| = k fails r-goodness" is equivalent to M_r(n) < k, and f(k,n) = min{r ≥ 0 : M_r(n) < k}. Monotonicity of M_r in r is not needed.
4. *Rows are enough.* S = {all primes ≤ n} has π(n) primes and covers all of [n], so M_{π(n)}(n) ≤ π(n). So the first R with M_R(n) ≤ π(n) exists and R ≤ π(n). For k > π(n), M_R(n) < k, so f(k,n) ≤ R, and the minimum is read from M_0..M_R.
5. *Edge cases.* M_0(n) = n − 1, because only 1 is covered by ∅. So f(n,n) = 0 for every n ≥ 2. At n = 2 and 3, k = n is the only k with k > π(n), and the rows are [1] and [2]. With the convention r ≥ 1 instead, f(n,n) = 1, since {2} covers 1 and 2. This changes only the cells with k = n.

All 119 rows in `first/out` have M_0(n) = n − 1, end at the first r with M_r ≤ π(n), and have no extra files. `first/logs/f_table.txt` equals my recomputation from the rows.

## Claim 3 (checker): confirmed

**Reading `check983.py` line by line:**

- *Witness check.* It requires distinct elements of [n] and exactly M of them. Method (a) enumerates subsets of the relevant primes of size min(r, #relevant); coverage is monotone, so this is exact. Method (b) is exact too: every S covers exactly the elements whose supports lie in U = ∪{t ∈ others : t ⊆ S}. Lonely primes never lie in U, so they add their singleton counts independently.
- *Cuts.* Each cut must be exactly r distinct primes ≤ n. Any such set gives a true constraint.
- *Sinz counter (`at_most`).* It is the standard sequential counter, index for index. The cases k < 0, m ≤ k, k = 0 and m = k + 1 are handled. `at_least(L, k)` is `at_most(¬L, |L| − k)`.
- *`lex_greater_equal`.* This is the usual one-sided encoding: e_t is forced true when the prefix is equal, and a clause guarded by e_{t−1} forbids (0, 1) at position t.
- *Class order.* Classes are built by increasing m, and the clause (¬larger ∨ smaller) fills each class from its smallest element.
- *Dominance.* For all b, a ∈ [n] with supp(b) ⊊ supp(a) (Python's `<` on frozensets is proper subset), the clause is (¬b ∨ a). This includes b = 1, so 1 ∈ A forces A = [n], which is correct.
- *Elements with more than r prime factors* get unit clauses. **This is a fourth non-cut constraint that claims.md does not list** (defect 2).
- *Interchangeable primes.* For p with p² > n, grouped by ⌊n/p⌋ = Q, the row of p lists p·u for u = 1..Q with |supp(p·u)| ≤ r. The row is ordered by class (first appearance of supp(u)) and then by u. This ordering depends only on u, so rows of one group align position by position and have equal length.

**Proof that the non-cut constraints keep a valid A of size ≥ M + 1.** Let A be r-good with |A| ≥ M + 1.

- (0) Add B = {m : |supp(m)| > r}. This keeps A good (B is never covered) and the size only grows.
- (1) Dominance. While some b ∈ A, a ∉ A has supp(b) ⊊ supp(a), replace b by a. Every S that covers a covers b, so no count rises. Σ|supp| strictly increases, so this stops. B stays inside: a ∉ A forces |supp(a)| ≤ r, hence |supp(b)| < r.
- (2) Interchangeable primes. For a group G (primes > √n with the same Q), any permutation π of G gives a bijection σ(p·u) = π(p)·u of [n]. This works because u ≤ Q < √n < p, so no prime of G divides u, and the product of two primes of G exceeds n. Then supp(σ(m)) = π(supp(m)). So σ preserves goodness, size, B and dominance (inclusions are preserved), and it maps each class onto a class keeping the order of u. Sort each group's class-count vectors into non-increasing lexicographic order. Rows of a group G′ use cofactors u < √n, so groups act on disjoint sets and do not interfere.
- (3) Class order. Replace each class's members in A by its smallest elements, keeping the counts. Coverage depends only on class counts, so the set stays good. Dominance ("a nonempty class forces all strictly larger classes full"), the count vectors and B are unchanged.

After (3) every block of a row is filled from the front. For blocks of equal length filled from the front, lexicographic order on elements equals lexicographic order on counts. So the checker's clauses row_p ≥_lex row_q (p < q consecutive) hold. All cuts hold for every good set. Hence an UNSAT CNF for size M + 1 proves M_r(n) ≤ M. There is also a shortcut: σ preserves the order within classes, so sorting by the element-level rows after step 3 works as well.

I found no wrong class-variable ordering, no lexicographic direction error, no off-by-one in the counters, and no wrong handling of 1 or of elements with more than r primes.

**Tests.**

| test | result |
|---|---|
| `test_encodings.py`: at_most, at_least and lex checked exhaustively against brute force (m ≤ 7, k from −1 to m + 1; lex length ≤ 5) | 5965 cases, 0 failures |
| `test_checker.py size-m`: checker's CNF for size **M**, every one of the 893 claims | 893/893 SAT. The witness's canonical form (steps 0–3, my own code) is good, has exactly M elements, and is **accepted** by the CNF as units, in 893/893 claims. 209 raw CaDiCaL models are not good sets, which is expected: the cut list is only a partial description |
| `test_checker.py full`: checker's encoding with **all** C(π(n), r) cuts, n = 2..45, every row (228 pairs) | SAT at M and UNSAT at M + 1 in all 228, matching my reduction-free solver |
| `test_checker.py random`: 834 random good sets (n = 6..40, r = 1..4), canonicalized and fed to the non-cut part of the CNF | 0 failures |
| `test_checker.py no-symmetry`: same cut list, symmetry off, size M + 1, 56 claims (n = 70, 80, …, 120, all r) | 40 SAT, every model is a bad set (a good one would contradict the PASS). 16 UNSAT (r ≤ 2, and r = 4 at n = 70, 80) |
| `test_planted.py` on n = 80 r = 7, 60 r = 5, 100 r = 5, 30 r = 3 | intact claim PASS. M − 1 with the witness minus one element: `cnf-satisfiable`. M + 1 with an extra element: `witness-violated`. Each cut altered (smallest prime replaced): 1/36, 4/25, 7/70 and 3/6 fail with `cnf-satisfiable`, the rest still PASS (an altered cut is still a true constraint). All dominance clauses removed: UNSAT for 80/7 and 30/3, SAT with a bad model for 60/5 and 100/5. A proof holding only the empty clause: NOT VERIFIED. **Planted unsound encoding (dominance reversed): the checker PASSes the false claim M − 1 in all four** (defect 1) |
| `test_drop.py`: dominance clauses in the DRAT core that are not implied through other binary clauses, dropped one at a time, original proof | n = 80 r = 7: 9 of 12 make drat-trim answer NOT VERIFIED. n = 60 r = 5: 4 of 12. n = 100 r = 5: 3 of 12. The others are re-derivable by unit propagation |
| Re-run of the current checker on **all 893** claims (n = 2..120) | 893/893 PASS (largest: n = 120, r = 9, 120 cuts, 353 s) |

## Claim 2 (values): confirmed for 2 ≤ n ≤ 120

- **Witnesses (lower bounds).** `witness_brute.cpp` enumerates every set of min(r, π(n)) primes ≤ n, not only the relevant ones. All 893 witnesses of `first/out` and all 965 of `second/out` (n ≤ 141) are good and have M elements. Result: 1858 witnesses, 0 bad.
- **Upper bounds without any reduction** (no dominance, no class order, no symmetry):
  - `exact_dfs.cpp` is a plain branch and bound from the definition, using all sets of min(r, π) primes and only the bound |A| + remaining. It computes the maximum without being told M. It agrees on 220 pairs: every row for n = 2..43, plus n = 44 with r ≤ 5.
  - `cegar_plain.cpp` is my own counterexample-guided SAT search. It uses CaDiCaL as a library and a totalizer encoding, not Sinz. Its only constraints are "at least M + 1" and cuts found from exact enumeration, and it checks that no cut is ever repeated. It proves UNSAT at M + 1 for every row n = 2..64 and n = 65 with r ≤ 6.
  - n = 65, r = 7 was proved with `cegar_doll.cpp`, which adds the prefix bounds |A ∩ [1..j]| ≤ M_r(j). Those bounds use values already verified for j < 65.
  - A short sweep (6 s per case) also proved 56 low-r pairs for n = 66..82.
  - In total, **rows n = 2..65 are fully verified without reductions**: 435 pairs, all agreeing.
- **Checker re-run.** The current checker passes all 893 claims, n = 2..120, every r (`logs/checks_2_100_*.log`, `logs/checks_101_120.log`), 0 FAIL. The longest was n = 120, r = 9 at 353 s. All 893 stored reports in `first/check/` are PASS with DRAT, and their n, r, M and cut counts match the claim files. Every file name matches its content.
- **First vs second.** The 774 shared pairs with r ≥ 1 all agree, and the f tables agree except for the 119 cells with k = n (convention, Claim 1). The first program's not-yet-checked files for n = 134–140 (67 files, still being produced at the time) also agree with the second.

## Claim 4 (second program): confirmed

By reading `m983.cpp`:

- *canAdd* is exact. For every small-prime set P ⊇ small(e) with |P| + [e has a large prime] ≤ r, it takes e's own column plus the best other large columns. The histogram is maintained exactly for |P| ≤ r − 1, which is the only place it is read. Weights stay ≤ r, inside the histogram width r + 2.
- *update* is exact.
- *commitClosure* adds the smaller members of e's class (C2) and every member of the strictly larger classes (C1).
- *excludeClosure* removes members of the strictly smaller classes.
- *The two bounds:*
  - prefix bound: chosen + M_r(e) < T, with doll[n] = T and doll[0] = 0;
  - count bound: chosen + e − outBelow < T, where outBelow counts exactly the excluded elements ≤ e.
- *C3* compares columns of consecutive large primes with the same quotient, reading m from Q down to 1. By the time q·m is reached, q′·m and q·m′ (m′ > m) are already decided, and the tie flag is set and restored correctly.
- *`witnessIsGood`* enumerates with Gosper's hack over all min(r, |U|)-subsets and is exact.

The completeness argument (a canonical set exists, and both branches remain legitimate under the propagation) is correct.

**Common mode.** Both programs use the same three reductions:

- C1 equals the checker's dominance clauses, with the same semantics, applied to classes, and with free classes trivially satisfied.
- C2 equals the class order.
- C3 equals the interchangeable-primes symmetry, with a different but equally valid lexicographic order (element patterns read from m = Q down to 1, against class blocks).

I proved these rules above, so the shared rule is correct. But the agreement of the two programs is not evidence for it. The evidence comes from the reduction-free computations (n ≤ 65) and from `brute.py`: its log `second/logs/brute.txt` agrees with both programs on all 161 values for n ≤ 24. I did not re-run `brute.py`; my own solver covers n ≤ 43.

## Claim 5 (comparisons): confirmed

`recompute_comparisons.py` reads only the published rows (`logs/comparisons.txt`):

- A400042, n = 2..28: 27/27 terms equal f(π(n) + 1, n). This includes 0, 0 at n = 2, 3, which needs r = 0.
- Balsa's CSV: 276/276 cells of f(π + t, n), t = 1..4, 12 ≤ n ≤ 80, agree. π(n) in the CSV is correct. Its R(n) column differs from the formula at n = 22, 23, 24 (4 against 5).
- R(n) = min(2s + 1, min_i π(n/p_i) + i − 1) equals f(π(n) + 1, n) for every 4 ≤ n ≤ 120 (first) and 4 ≤ n ≤ 141 (second). At n = 2, 3, f = 0 while R = 1.

I could not compare `first/data/oeis/b400042.txt` ("synthesized from sequence entry") with OEIS itself.

## Defects, most serious first

1. **The certificate is "DRAT plus a paper lemma", and nothing executable checks the lemma.** For most claims with r ≥ 3, the cut list alone does not refute M + 1: 40 of the 56 sampled claims are SAT without the symmetry and dominance clauses. So the DRAT proof shows only that no *canonical* set of size M + 1 exists. The checker re-implements the solver's reductions, and the second program uses the same ones (C1–C3), so neither is independent on this point. The checker's controls cannot detect an error here either: with dominance planted in the wrong direction it PASSes a false M − 1 on all four claims tried.
   - *Could it change a value?* Only if the lemma were false. I proved it above and found the encoding faithful. Reduction-free computations agree for n ≤ 65, and the canonical-acceptance test passes on all 893 witnesses.
   - *Advice:* state the lemma and its proof wherever the certificate is presented.
2. **claims.md omits the unit clauses** that force elements with more than r prime factors into A. They are a fourth non-cut constraint. They are sound because the CNF asks for "at least M + 1". *Could it change a value?* No.
3. **The README's argument sorts by class-count vectors, but the checker encodes element-level lexicographic order.** They coincide only because of the class-order constraint (blocks filled from the front, equal block lengths), and the README does not say so. *Could it change a value?* No. The fix is a sentence, or the shortcut noted in Claim 3.
4. **"Proof truncated to half" is not a reliable negative control.** On n = 60 r = 5 and n = 30 r = 3 the half proof verifies and the checker PASSes with it, because the first half already holds a complete refutation. A lemma with one literal negated also verifies when backward checking does not use that lemma (n = 60 r = 5, n = 100 r = 5). drat-trim behaves soundly here, but the README presents truncation as a control on the basis of a single case. *Could it change a value?* No.
5. **`compare983.py` takes (n, r) from file names, not from the files' contents**, and does not require the check report to be PASS. A misnamed file would put a value in the wrong cell. All 893 names match their content and their reports. *Could it change a value?* Only through a misnamed file, and there is none.
6. **Range of the second program.** For 121 ≤ n ≤ 141 the upper bounds rest on `m983` alone. I checked the witnesses, and the unchecked first-program files for n = 134–140 agree. *Could it change a value?* Only upward, if the search missed a set: lower bounds are certified there, upper bounds are not. Do not present that range as checked.
7. **Convention.** f(n,n) = 0 for every n with r ≥ 0, which matches A400042. `second/README.md` defines f with r ≥ 1. The published f table contains these 119 cells. State the convention next to the table. *Could it change a value?* No M changes; f(n,n) would be 1 under the r ≥ 1 convention.
8. **Provenance.** The A400042 terms come from a synthesized b-file that I could not check against OEIS. *Could it change a value?* No M changes, but the comparison could be wrong if the file is.

## Note on the earlier check reports

The README says the stored reports for n ≤ 100 were produced before witness method (b) was added. I re-ran the current `check983.py` on all 693 claims with n ≤ 100 and they all PASS, so that caveat no longer matters.
