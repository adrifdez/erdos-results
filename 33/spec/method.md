# Erdős #33, finite square completion: specification for two independent programs

## Definitions

S = {m² : m ≥ 0} = {0, 1, 4, 9, …} (0 is a square). For N ≥ 0,

q(N) = min { |D| : D ⊆ [0, N], [0, N] ⊆ D + S },

a(k) = max { N : q(N) ≤ k }.

q is non-decreasing: if D covers [0, N], then D ∩ [0, N−1] covers [0, N−1], because d + m² = n ≤ N − 1 forces d ≤ N − 1. So a(k) is well defined, and a(k) = N is equivalent to two facts: some D with |D| ≤ k covers [0, N] (a witness, checked directly), and no D with |D| ≤ k covers [0, N + 1] (an exhaustive search). Since adding elements never hurts, the search may look for |D| = k exactly, or for |D| ≤ k; say which and why it is equivalent.

## What is known (data in `../data/`)

- a(1…27) exact (Martini, submission m2y7b4, verified; two provers): 1, 4, 6, 11, 14, 20, 25, 33, 40, 46, 55, 61, 70, 78, 90, 98, 113, 121, 134, 144, 160, 169, 187, 198, 218, 229, 247 (`known_values.txt`).
- a(28) = 258 (Beltran, b8n53t, one program, PARTIAL) and a(29) = 280 (Beltran's repository only, one program).
- Witnesses: a(30) ≥ 293, a(31) ≥ 317 (`witnesses.txt`: k, N, the set D).

## Target

Decide, with an exhaustive search that is proved correct in writing:

1. q(259) > 28, so a(28) = 258;
2. q(281) > 29, so a(29) = 280;
3. q(294) > 30, so a(30) = 293 (new);
4. only if 3 finishes in time and the estimate allows it: q(318) > 31, so a(31) = 317.

If a search instead finds a covering set, that is a result too: print it, check it, and stop that target.

## Facts you may use (prove them in your README)

- 0 ∈ D, since 0 = d + m² forces d = 0.
- 2 is covered only by d ∈ {1, 2} and 3 only by d ∈ {2, 3}. In general n is covered only by d ∈ {n − m² : m² ≤ n}.
- An element d covers at most ⌊√(M − d)⌋ + 1 points of [0, M].
- LP duality: if weights y_n ≥ 0 on the uncovered points satisfy Σ_{n ∈ (d + S) ∩ U} y_n ≤ 1 for every candidate d, then at least ⌈Σ y_n⌉ more elements are needed. Use exact rational or scaled integer arithmetic; no floating point in any bound.

## Requirements for both programs

- C or C++ (GMP only if needed), with a Python driver if useful. Exact integer arithmetic everywhere a verdict depends on it.
- The search space must be split into independent pieces (subtrees) that run in parallel on THREADS threads and are checkpointed one file per finished piece, written atomically (temporary file, then rename). A restart skips finished pieces. A summary script checks that the pieces cover the whole space with no gap, sums the node counts, and prints `RESULT k=<k> N=<N+1> INFEASIBLE nodes=<n>` or `RESULT k=<k> N=<N+1> COVERS <set>`. Any missing piece gives `INCOMPLETE`.
- Every covering set the program reports is checked point by point by the program and again by the summary script.
- README.md (English): the method, a written proof that the search is exhaustive (every pruning rule, every symmetry or dominance argument, every bound), the controls and their outputs, measured rates and the cost estimate.
- Controls that must pass:
  - brute force for small N: q(N) for N ≤ 40 or so, against a plain enumeration written separately;
  - all 27 known values: for every k ≤ 27, the program finds a covering set of size k for [0, a(k)] and proves that none of size k covers [0, a(k) + 1];
  - the witnesses in `witnesses.txt` are accepted by the checker.
- Controls that must fail: at least three deliberately broken builds (for example a pruning bound off by one, a candidate skipped, a wrong dominance rule), each shown to be caught by the controls.
- Measure the rate on k = 26 and 27 and give an estimate for targets 1–4 on 8 threads. Do not run targets 1–4 themselves: deliver `job/run.sh`, which compiles, runs the controls quickly, runs targets 1, 2 and 3 in that order with checkpointing and resume, and writes `out/summary.txt`.

## Independence

Program 1 and program 2 are written by separate instances that do not see each other's code. They must differ in design, so that one bug is unlikely to hit both:

- Program 1: branch on the uncovered point with the fewest candidate shifts (minimum remaining values). Candidates are non-dominated shifts, ordered by coverage. A shift that fails may be forbidden in later sibling branches (prove it). Bound: an LP dual bound with integer weights, plus a simple capacity bound.
- Program 2: branch on the smallest uncovered point, with candidates in increasing order of d. No forbidding of failed shifts and no dominance. Bound: a different one from program 1's. Examples are a sorted-capacity counting bound over a suffix of the interval, or a dual bound with a different weight scheme. Use a failure cache only if its correctness is proved.

You may read the published write-ups of others (the submissions m2y7b4 and b8n53t on erdosproblemaday.com, and the READMEs of github.com/rolottr/erdos-33-square-completion-records and github.com/Mandrilsquad1441/erdos-resultados/tree/main/erdos33) for ideas. Do not download or run their code. Do not read erdosproblems.com.
