# Second program: exact combinatorial search, no SAT

Computes M_r(n), the largest |A| with A ⊆ {1, …, n} such that no set of at most r primes covers more than r elements of A (P covers a when every prime factor of a is in P; 1 is covered by every P). Then f(k, n) = min{r : M_r(n) < k}; this program reports rows from r = 1, and `brute.py` gives both conventions (r ≥ 0 and r ≥ 1).

It was written without looking at the SAT program or its files. It uses no SAT, no LP and no cut generation.

## Files

- `m983.cpp`: the search. `./m983 r N rows/row_r.txt` computes row r for n = 1..N and resumes from what the file already holds. A fifth argument `plain` turns off the dominance rule C1 (used as a control).
- `rows/row_r.txt`: one line per n: `n r M witness | seconds nodes check-seconds`.
- `out/nNNN.txt`: one line `n r M witness` for r = 1, 2, … up to the first r with M_r(n) ≤ π(n). Made by `assemble.py rows out N`.
- `brute.py`: brute force from the definition of f(k, n), and a witness checker (`brute.py check out/*.txt`).
- `compare.py out brute.txt table983.csv`: compares with the brute force, A400042, Balsa's table and the formula R(n).
- `run.sh N R W`: computes rows 1..R up to N with W single-threaded processes and assembles `out/`. It resumes from `rows/`.

## Method

For each r, M_r(1), M_r(2), … are computed in order (a Russian-doll search over the prefixes {1, …, j}).

1. **M_r(n) ∈ {M_r(n−1), M_r(n−1) + 1}.** If A ⊆ {1..n} is good, so is A ∖ {n} ⊆ {1..n−1} (the property passes to subsets), so |A| ≤ M_r(n−1) + 1. It only remains to decide whether a good A of size T = M_r(n−1) + 1 exists.
2. **Quick test.** If the witness for n − 1 plus the element n is good (checked as in point 8), M_r(n) = T. Otherwise, search.
3. **Search.** The elements n, n−1, …, 1 are decided (in or out) depth first.
4. **Bounds.** With the elements above j decided and c of them in, A ∩ {1..j} is good, so it has at most M_r(j) elements: if c + M_r(j) < T, prune (for j = n, T is used, a bound by point 1). Also prune if c + #{e ≤ j not excluded} < T. Elements ≤ j already committed in (point 7) lie in {1..j}, so both bounds still hold.
5. **Elements with more than r distinct primes.** No set of ≤ r primes covers them, so adding them never breaks the condition: always in, without a check.
6. **Exact test when adding e.** If A is good, A ∪ {e} is good iff every P ⊇ primes(e) with |P| ≤ r covers at most r − 1 elements of A (only the coverages of those P change, by one). The maximum is computed exactly with small primes p ≤ √n (at most 4 for n < 121) and large primes q > √n. Each a ≤ n has at most one large prime. For P = P_s ∪ P_l, the number covered is base(P_s) + Σ_{q∈P_l} w_q(P_s), where base(P_s) counts the chosen elements without a large prime whose primes lie in P_s, and w_q(P_s) the chosen elements q·m with the primes of m in P_s. For each P_s ⊇ (small part of e) with |P_s| + [e has a large prime] ≤ r, the best P_l is the large prime of e (if any) plus the k = r − |P_s| − [·] large primes with the largest w_q(P_s); a smaller P_l can be padded and covers no less. All P_s are visited, so this is the exact maximum over all P. The w are kept in histograms per P_s.
7. **Canonical forms.** If a good A of size T exists, one of size T exists that satisfies at once:
   - **C1 (dominance by support):** if primes(e′) ⊊ primes(e) and e′ ∈ A, then e ∈ A.
   - **C2 (classes):** among the elements with the same set of primes, the chosen ones are the smallest.
   - **C3 (symmetric columns):** if q < q′ are primes above √n with ⌊n/q⌋ = ⌊n/q′⌋, the pattern of q's column (which q·m are in A, read from m = ⌊n/q⌋ down to m = 1) is lexicographically ≥ that of q′.

   Proof. Among the good A of size T take one that maximises Σ_{a∈A} |primes(a)|.
   C1: if e′ ∈ A, e ∉ A and primes(e′) ⊊ primes(e), then A − e′ + e is good (every P that covers e covers e′, so no coverage rises) and has a larger sum, a contradiction.
   C2: replacing the chosen elements of a class by the smallest ones of the class changes no coverage (coverages depend only on supports) nor the sum, and C1 still holds by the same maximality argument.
   C3: q·m ↦ q′·m (and back) is a bijection of {1..n} onto itself, because ⌊n/q⌋ = ⌊n/q′⌋ and m < √n < q is divisible by neither q nor q′; it renames q ↔ q′ in the supports, so it maps good sets to good sets, keeps the sum (hence C1) and maps each class to another with the same cofactors m in the same order (hence C2). Sorting the columns of each type by adjacent transpositions reaches C3 without losing C1 or C2.
   Implementation, with immediate propagation: putting e in also puts in, at once and each with the exact test of point 6, every undecided element of its class smaller than e (C2) and every element of the strictly larger classes (C1); if one does not fit or was already excluded, the branch dies. Excluding e excludes at once every undecided element of the strictly smaller classes (contrapositive of C1). So an undecided element is never forced, and both branches are legitimate. For C3, when q·m is reached, q′·m′ and q·m′ for m′ ≥ m are already decided (they are larger), so the lexicographic comparison is carried step by step, also when q·m arrives already committed or excluded.
   The bound of point 4 holds for every good set, so restricting to canonical sets loses no solution.
8. **Witnesses.** Each value carries an explicit A. `m983` checks it by a path separate from the search: it enumerates all subsets of size min(r, |U|) of U, the primes dividing some element of A with ≤ r primes, and counts the covered elements with bit masks (exact size suffices because coverage grows with P, and primes outside U cover nothing new). `brute.py check` repeats this in Python over all sets of min(r, π(n)) primes ≤ n.

Upper bounds come only from the exhaustive search (points 1 to 7); lower bounds from the witnesses.

## brute.py

From the definition, without reduction: for each r from 0 to π(n), it takes every set of r distinct primes among the primes ≤ n and the first r primes > n (any prime > n behaves alike, since it divides nothing ≤ n), computes which elements of {1..n} each covers by factoring, and goes through the 2^n subsets A, marking those with some set of r primes covering more than r. It gives f(k, n) as the least r ≥ 1 with every A of size k marked (and also with r ≥ 0, the convention of A400042), and M_r(n) as the largest unmarked A. Prime sets with the same coverage are counted once.

## Controls

- `brute.py` for n = 2..24 (about 5 minutes in all; n = 24 takes 155 s): all M_r(n), r = 1..π(n), and all f(k, n), k = π(n)+1..n, agree (`logs/brute.txt`, `logs/compare.log`).
- `brute.py check`: the 426 witnesses with n ≤ 80 are good (`logs/check80.log`). `m983` also checks every witness as it writes it, for every n.
- A400042 (n = 2..28): all 27 terms agree. A400042 allows r = 0: with that convention f(n, n) = 0 (the set {1..n} contains 1, which the empty set covers), hence 0 at n = 2, 3, where π(n) + 1 = n; with r ≥ 1 it is 1.
- Balsa's table (12 ≤ n ≤ 80, f(π+1..π+4, n)): all 276 cells agree.
- Three versions of the program give the same M_r(n): the first without C1, propagation or the quick test (n ≤ 80, r ≤ 10, 10 min); the second with C1 and no propagation (to n = 117–120); the final one, 1.8 s to n = 80.

## Times (final version, one thread, shared machine)

`logs/timing.log`, by decades of n: search time of the needed (n, r) pairs and the slowest one.

- n ≤ 80: 0.4 s in all; slowest pair 0.1 s.
- 81–100: 7 s; 101–110: 22 s; 111–120: 76 s (slowest (119, 9), 27 s).
- 121–130: 450 s; 131–140: 500 s (slowest (138, 9), 77 s).
- The expensive part is the refutations (composite n where M does not grow) in rows r ≥ 3.
