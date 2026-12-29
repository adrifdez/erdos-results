# Second exhaustive search for Erdős problem #838 (abstract order types, deletion chains)

This folder holds an independent implementation of the search described in the specification: for given N and T it decides whether some abstract order type on N points has at most T subsets in convex position, by growing abstract order types one point at a time and keeping only the types allowed by the deletion-chain lemma.

Files:

| File | Content |
|---|---|
| `search.cpp` | the search (C++17, threads), plus a point-set counting mode and a list-checking mode |
| `recount.py` | independent recount of convex subsets of integer point sets (convex hulls of all subsets) |
| `canon.py` | converts lists of 0/1 orientation strings to the canonical form defined in section 5 |
| `controls.sh`, `recount_test.py`, `canon_test.py` | the control runs |
| `run_main.sh` | the main runs |
| `../logs/second/controls/` | summary and full output of every control run |
| `../logs/second/main/` | full output and `/usr/bin/time -v` reports of the main runs |
| `../data/second/n15_t1156/`, `../data/second/n15_t1166/` | tables, histograms and the kept lists of sizes 14 and 15 |
| `../data/second/n15_t1167_partial/` | table of the T = 1167 run, stopped after size 12 |

Sections 1–5 give the method and the proofs the specification asks for; sections 7–9 give the results, taken from the logs.

## 1. Definitions

Points are labelled `0 .. m-1` inside the program (`1 .. m` in the specification; only the order matters). A labelled type is an alternating map `χ` on ordered triples of distinct labels with values ±1. For four distinct labels `v1, v2, v3, v4`, in this order, put

    λ = ( [v2 v3 v4], −[v1 v3 v4], [v1 v2 v4], −[v1 v2 v3] ),   [a b c] = χ(a, b, c).

For real points with homogeneous coordinates `(x, y, 1)`, `λ` is the sign vector of the unique linear dependence `Σ λ_i (x_i, y_i, 1) = 0` (Laplace expansion of a 4×4 determinant with a repeated row). Swapping two of the four labels changes `λ` into `−λ` (checked directly on a transposition), and the reflection `χ → −χ` also changes `λ` into `−λ`. Hence the following three-way classification of a 4-set depends neither on the order of the labels nor on reflection:

- `λ` constant (all `+` or all `−`): the 4-set is cyclic, which an abstract order type forbids (for real points the last coordinate gives `Σ λ_i = 0`);
- two `+` and two `−`: the 4-set is in convex position;
- one sign different from the other three: the point with the odd sign lies inside the triangle of the other three (for real points `v_d = α v_a + β v_b + γ v_c` with `α, β, γ > 0`, which gives the pattern `(+, +, +, −)` up to sign).

A labelled abstract order type on `m` points is such a `χ` for which every 4-set is acyclic and, for every 5-set, the five three-term Grassmann–Plücker relations hold: for each `x` of the 5-set and the other four `y1, y2, y3, y4`, the three signs

    [x y1 y2][x y3 y4],   −[x y1 y3][x y2 y4],   [x y1 y4][x y2 y3]

are not all equal. (A transposition of the `y`'s permutes these three terms and multiplies them all by `−1`, so the condition does not depend on the order of the `y`'s.) Both conditions are local to 4- and 5-sets, so **the restriction of a type to any subset of its points is a type**.

A set `S` is in convex position iff none of its 4-subsets has a point inside the triangle of the other three, that is, iff all 4-subsets of `S` are in convex position. This depends only on `χ` restricted to `S`, so **a subset of `M ∖ p` is in convex position in `M ∖ p` iff it is in `M`**, and the property is hereditary (subsets of convex sets are convex). Sets of at most 3 points are always in convex position. `c_k(M)` is the number of convex `k`-sets and `conv(M) = Σ_k c_k(M) = 1 + m + C(m,2) + C(m,3) + Σ_{k≥4} c_k(M)`.

Two labelled types are isomorphic if one becomes the other by a relabelling and possibly a reflection. By the remarks above, convex position, `c_k`, `conv` and `W_m` are isomorphism invariants.

Every point set in general position gives a type: the orientations of real points satisfy the Plücker identity `[x y1 y2][x y3 y4] − [x y1 y3][x y2 y4] + [x y1 y4][x y2 y3] = 0` with all terms non-zero, so the three terms cannot share a sign, and 4-sets are acyclic as noted. Its convex subsets are the convex subsets of the type. So `f(N) ≥ min conv` over all abstract types on `N` points.

## 2. The deletion-chain lemma

Fix `N` and `T` and put `X = T − (1 + N + C(N,2) + C(N,3))`. For a type `M` on `m ≤ N` points,

    W_m(M) = Σ_{k=4..min(8,m)} C(N,k) / C(m,k) · c_k(M).

Terms with `k > m` are left out (they would read `0/0` with `c_k = 0`).

**Lemma 1 (averaging).** For a type `M` on `m ≥ 4` points, `Σ_{p ∈ M} W_{m−1}(M ∖ p) ≤ m · W_m(M)`. Hence some `p` has `W_{m−1}(M ∖ p) ≤ W_m(M)`.

*Proof.* By section 1 the convex `k`-sets of `M ∖ p` are exactly the convex `k`-sets of `M` not containing `p`, and a `k`-set of `M` avoids exactly `m − k` of the `m` points. So `Σ_p c_k(M ∖ p) = (m − k) c_k(M)`. For `4 ≤ k ≤ min(8, m − 1)` we have `C(m−1,k) = C(m,k)(m−k)/m > 0`, so

    Σ_p C(N,k)/C(m−1,k) · c_k(M ∖ p) = C(N,k) · m / ((m−k) C(m,k)) · (m−k) c_k(M) = m · C(N,k)/C(m,k) · c_k(M).

Summing over `k = 4 .. min(8, m−1)`: `Σ_p W_{m−1}(M ∖ p) = m · W_m(M) − [m ≤ 8] · m · C(N,m) c_m(M) ≤ m · W_m(M)`, because the term `k = m` of `W_m`, if present, is non-negative. The minimum is at most the average. ∎

**Lemma 2 (deletion chain).** If a type `P` on `N` points has `conv(P) ≤ T`, there is a chain `P = M_N ⊃ M_{N−1} ⊃ … ⊃ M_3`, each obtained from the previous one by deleting one point, with `W_m(M_m) ≤ X` for every `m`.

*Proof.* `W_N(P) = Σ_{k=4..8} c_k(P) ≤ Σ_{k≥4} c_k(P) = conv(P) − (1 + N + C(N,2) + C(N,3)) ≤ X`. Given `M_m` with `W_m(M_m) ≤ X` and `m ≥ 4`, Lemma 1 gives a point `p` with `W_{m−1}(M_m ∖ p) ≤ W_m(M_m) ≤ X`; put `M_{m−1} = M_m ∖ p`, which is a type by section 1. Repeat down to `m = 3` (`W_3 = 0`). ∎

Since the lemma is about abstract types, the search below finds every abstract type on `N` points with `conv ≤ T`; if it finds none, then no point set has `conv ≤ T`, so `f(N) > T`.

## 3. The search

Level 3 holds the single class of 3 points (`χ(0,1,2) = +1`; the other sign is its reflection). For `m = 4 .. N`, level `m` is computed from the stored representatives of level `m − 1` as follows.

1. Each kept class of level `m − 1` is stored by its canonical string (section 5), which decodes to a labelled type `R` on labels `0 .. m−2`. The new point gets label `z = m − 1`.
2. The unknowns are the signs `χ(i, j, z)` for the `C(m−1, 2)` pairs `i < j < z`. The search assigns them by backtracking in colex order: `(i, j)` comes before `(i', j')` iff `j < j'`, or `j = j'` and `i < i'`. Both signs are tried at every step.
3. After assigning the pair `(i, j)` the program evaluates the following constraints, and abandons the branch if one fails:
   - (C4) for every `a < i`: the 4-set `{a, i, j, z}` is acyclic;
   - (C5) for every 2-set `{u, v} ⊂ {0, …, j−1} ∖ {i}`: the Grassmann–Plücker relation of the 5-set `{u, v, i, j, z}` with distinguished element `x = i`; and, when `u < v < i`, also the relations of the same 5-set with `x = j` and with `x = z`.
4. With a threshold, the program also keeps the exact score of the convex sets already determined and a lower bound for some of the others, and abandons the branch when their sum exceeds the limit (section 3.2).
5. At a leaf (all unknowns assigned), the program recounts all convex subsets of the new type from scratch (section 4), stops with an error if this recount disagrees with the score accumulated along the path, applies the score test, and, if the type passes, computes its canonical string (section 5) and records it.
6. After all parents are done, the recorded strings are sorted and duplicates removed. The result is level `m`.

The constraints (C4) and (C5) are evaluated with bit masks (for a fixed `x`, the three terms of a relation are computed for all `v` at once). The program also contains a direct evaluation, one relation at a time, selected with the option `scalar`; the controls run both and require identical tables (kept classes, nodes, leaves).

The score at level `m < N` is `W_m`, kept iff `W_m ≤ X`. At level `N` the score is `Σ_{k≥4} c_k`, kept iff it is `≤ X`, that is iff `conv ≤ T`. Without a threshold everything is kept. All arithmetic is exact: with `D_m = lcm{C(m,k) : 4 ≤ k ≤ min(8,m)}` the program compares the integers `Σ_k C(N,k)·(D_m / C(m,k))·c_k` and `X·D_m`.

### 3.1 The extension step generates every one-point extension

**Lemma 3.** Every constraint on a 4-set or 5-set containing `z` is evaluated exactly once, and at that moment all unknowns it reads are assigned.

*Proof.* A constraint reads `χ` on some triples; the triples without `z` belong to `R` and are fixed, and a triple `{a, b, z}` is the unknown `(a, b)`. For each constraint we list its unknowns and the last of them in colex order; the evaluation happens right after that last unknown is assigned, when all earlier ones are assigned too.

- 4-set `{a < b < c, z}`: unknowns `(a,b), (a,c), (b,c)`; last `(b,c)`. It is evaluated by (C4) at the pair `(i,j) = (b,c)` with `a < i`, and nowhere else.
- 5-set `{p1 < p2 < p3 < p4, z}`, relation with distinguished `x`: it reads the six triples containing `x`, so its unknowns are the pairs `{x, y}` with `y ∈ {p1..p4} ∖ {x}` if `x ≠ z`, and all six pairs of `{p1..p4}` if `x = z`. The last one is `(p1,p4)` for `x = p1`, `(p2,p4)` for `x = p2`, and `(p3,p4)` for `x ∈ {p3, p4, z}`. In (C5) at the pair `(i, j)` the 5-set is `{u, v, i, j, z}` with `j = p4` (all of `u, v, i` are below `j`). The relation with `x = i` is evaluated whatever the position of `i` among `p1, p2, p3`, which covers `x = p1, p2, p3` at `(p1,p4), (p2,p4), (p3,p4)`. The relations with `x = j = p4` and `x = z` are evaluated only when `u < v < i`, that is when `i = p3`, at `(p3, p4)`. So each of the five relations of each 5-set is evaluated exactly once, at its last unknown. ∎

**Lemma 4 (completeness).** Without the pruning of section 3.2, the leaves reached from `R` are exactly the assignments for which the extended `χ` is a labelled abstract order type on `0 .. z`.

*Proof.* The extended map is alternating by construction (the program writes all six permutations of each triple). It is a type iff every 4-set is acyclic and every 5-set satisfies its five relations. Constraints on sets without `z` hold because `R` is a type. Those on sets with `z` are exactly (C4) and (C5), each evaluated once with fixed inputs (Lemma 3); values assigned at depth `≤ d` are not changed below depth `d`. If an assignment is a type, every check along its root-to-leaf path passes, and since both signs are tried at every depth the backtracking reaches its leaf. If a leaf is reached, every constraint containing `z` was checked and passed, so it is a type. ∎

### 3.2 Pruning inside the extension step

Write the score of a type on `m` points as `Σ_{k≥4} coef_k c_k` (`coef_k = C(N,k) D_m / C(m,k)` for `4 ≤ k ≤ min(8,m)` and `0` for larger `k` when `m < N`; `coef_k = 1` for all `k ≥ 4` at `m = N`), and the limit as `X·D_m` (`X` at `m = N`). For a completion `M` of the current branch, `c_k(M) = c_k(R) + (number of convex k-sets of M containing z)`, because the convex sets of `R` stay convex (convexity of a set depends only on its own triples) and no other set without `z` exists. So

    score(M) = Σ_k coef_k c_k(R) + Σ_{U convex in M, z ∈ U, |U| ≥ 4} coef_{|U|}.

**(A) Exact part.** A set `U ∋ z` with at least three old points has a largest old point `j_U` and a second largest `b_U`; all triples of `U` containing `z` are unknowns `(a, b)` with `a < b` in `U`, and the last of them in colex order is `(b_U, j_U)`. So once `(b_U, j_U)` is assigned, the convexity of `U` is decided. Right after assigning `(i, j)` (and after (C4) for it), the program enumerates the convex sets `U` with `(b_U, j_U) = (i, j)`, that is `U = S ∪ {i, j, z}` with `S ⊆ {0, …, i−1}`, and adds their coefficients to a running value `score`. Every convex `U` with `|U| ≥ 4` is counted exactly once, at its own pair, so at any node `score` is the exact contribution of the convex sets decided so far, and at a leaf it is the exact score. (The enumeration is in section 4; the leaf recount checks it.)

**(B), (C), (D) Lower bounds for undecided 4-sets.** These use the following lemma.

**Lemma 8 (sector lemma).** Let `M` be a type, `p ≠ q` two of its points and `E` a non-empty set of points not containing `p` or `q`. Put `s_a = χ(p, a, q)` for `a ∈ E`. Then there are `c ∈ E` and `ε ∈ {+1, −1}` with `s_c = ε` and `s_a = ε χ(p, a, c)` for every `a ∈ E ∖ {c}`.

The vector `σ_{p,E}(c, ε) = (ε χ(p,a,c) for a ≠ c, ε at c)` depends only on the triples of `R` through `p` when `p, a, c` are old points; we call it a *sector vector* of `p` over `E`.

*Proof.* Work with signed elements `x^α` (`x ∈ E`, `α = ±1`) and put `ψ(x^α, y^β) = αβ χ(p, x, y)` and `ψ(x^α, q) = α χ(p, x, q)`. For each `a ∈ E` let `u_a = a^{s_a}`, so that `ψ(u_a, q) = +1`. On `{u_a : a ∈ E}` put `u ≺ u'` iff `ψ(u, u') = +1`. This is a tournament (alternation, uniformity). It has no 3-cycle: if `ψ(u1, u2) = ψ(u2, u3) = ψ(u3, u1) = +1`, take the Grassmann–Plücker relation with distinguished element `p` on the underlying points `x1, x2, x3, q`; replacing each `xi` by `ui` multiplies all three terms by the same sign (each term contains each element once), so its terms are `ψ(u1,u2)ψ(u3,q) = +1`, `−ψ(u1,u3)ψ(u2,q) = +1`, `ψ(u1,q)ψ(u2,u3) = +1`, all equal, which a type forbids. So `≺` is a total order. Let `u_c = c^ε` be its maximum; then `ε = s_c`, and for `a ≠ c`, `ψ(u_a, u_c) = +1` reads `s_a ε χ(p, a, c) = +1`, that is `s_a = ε χ(p, a, c)`. ∎

**Lemma 9 (forced signs).** Let `M` be a completion, `E = {0, …, j−1}` with `j ≥ 2` (so that all `χ(a, b, z)`, `a, b ∈ E`, are assigned at every node of block `j`), `a ∈ E`, `E_a = E ∖ {a}`, `K_a = (χ(a, b, z))_{b ∈ E_a}` (known), and `p ≥ j` an old point. Let `V` be the set of values `ε χ(a, p, c)` over all `(c, ε)` with `c ∈ E_a` and `σ_{a,E_a}(c, ε) = K_a`, together with the values `ε` for which `K_a = (ε χ(a, b, p))_{b ∈ E_a}`. Then `χ(a, p, z) ∈ V`.

*Proof.* Lemma 8 at the point `a` with `q = z` and the set `E_a ∪ {p}` gives `(c, ε)` with `c ∈ E_a ∪ {p}`. If `c ∈ E_a`, restricting to `E_a` shows `σ_{a,E_a}(c, ε) = K_a`, and the coordinate `p` gives `χ(a, p, z) = ε χ(a, p, c)`. If `c = p`, the coordinates in `E_a` give `K_a = (ε χ(a, b, p))_b`, and the coordinate `p` gives `χ(a, p, z) = ε`. ∎

At the first node of block `j ≥ 2` the program computes, for every old `p ≥ j` and every `a ∈ E`, the set `V`. If some `V` is empty, no completion exists and the branch is abandoned. If `V` has one element, `χ(a, p, z)` is *forced*, and so is `χ(p, a, z) = −χ(a, p, z)`. By Lemma 8 (at `p`, with `q = z` and the set `E`), `(χ(p, a, z))_{a ∈ E}` is a sector vector `σ_{p,E}(c, ε)`; call `(c, ε)` *admissible* if its vector agrees with all forced values. If no sector is admissible, the branch is abandoned. For a 4-set `{a, b, p, z}` with `a, b ∈ E`, the vector `λ` in the order `(a, b, p, z)` is `(−s_b, s_a, χ(a, b, z), −χ(a, b, p))` with `s = (χ(p, x, z))_x`, so a sector vector decides the convexity of all these 4-sets. Let `F_p(c, ε)` be the number of convex ones among them. The bounds are:

- (B) *current block*, `p = j`: at the node of pair `(i, j)`, the admissible sectors that also agree with the assigned values `χ(j, a, z) = −χ(a, j, z)` for `a ≤ i`; the bound is the least number, over these sectors, of convex 4-sets `{a, b, j, z}` with `a < b`, `i < b < j`. If no sector is left, the branch is abandoned.
- (C) *future points*, each `p > j`: the least `F_p(c, ε)` over admissible sectors.
- (D) *pairs of future points*, `j < p < q`: for each `a ∈ E` such that `χ(a, p, z)` and `χ(a, q, z)` are both forced, the convexity of `{a, p, q, z}` (`λ = (χ(p,q,z), −χ(a,q,z), χ(a,p,z), −χ(a,p,q))`) depends only on the unknown `χ(p, q, z)`; the bound is the smaller of the two counts obtained with `χ(p, q, z) = +1` and `−1`.

The program abandons a branch when `score + coef_4 · (B + C + D) > limit`.

**Lemma 5.** If a branch is abandoned (by an empty `V`, by no admissible sector, or by the inequality), no completion of it is a type with score at most the limit.

*Proof.* Empty `V` or no admissible sector contradicts Lemmas 8 and 9 for any completion that is a type. Otherwise, in a completion `M` that is a type, the true sector vectors are admissible and agree with the assigned values, so the true numbers of convex 4-sets in (B), (C), (D) are at least the bounds (each (D) pair takes one of the two values). The sets counted in `score` and in (B), (C), (D) are pairwise distinct: in `score` the old points are all `≤ j` with second largest `≤ i`; in (B) the largest old point is `j` and the second lies in `(i, j)`; in (C) exactly one old point exceeds `j` and none equals `j`; in (D) exactly two exceed `j`. All coefficients are non-negative, so `score(M) ≥ score + coef_4 (B + C + D) > limit`. ∎

The bounds (B), (C), (D) can be switched off with the option `nolookahead`. The controls require identical kept classes, leaves and passed counts with and without them (N = 12, T = 486 and N = 13, T = 662), and a run with the option `checklemma` verifies Lemma 8 directly on every leaf (for every ordered pair of points `p, q` and `E` = all other points).

### 3.3 The search is exhaustive

**Theorem.** Let `L_m` be the set of classes stored at level `m`. Then every class of types `M` on `m` points that has a deletion chain `M = M_m ⊃ … ⊃ M_3` with `score(M_j) ≤ limit` at every level is in `L_m`. In particular, at level `N` the search finds every class with `conv ≤ T` (Lemma 2), and without a threshold it finds every class.

*Proof.* Induction on `m`; level 3 holds the only class. Let `M` have such a chain, so `M_{m−1} = M ∖ q` has one too, and by induction `M ∖ q` is isomorphic to the stored representative `R` of its class: there is a bijection `φ` from the points of `M ∖ q` to `0 .. m−2` and a sign `ε` with `χ_R(φa, φb, φc) = ε χ_M(a, b, c)`. Extend `φ` by `φ(q) = z` and define `χ'(φa, φb, φc) = ε χ_M(a, b, c)` on all triples. `χ'` is isomorphic to `M`, hence a type, and it restricts to `R` on `0 .. m−2`, so by Lemma 4 its assignment is a leaf of the extension of `R` unless the pruning of section 3.2 cut it. The score is an isomorphism invariant and `score(χ') = score(M) ≤ limit`, so by Lemma 5 no pruning cut it, and the final score test keeps it. Its canonical string, which is that of the class of `M` (section 5), is recorded and survives deduplication. ∎

## 4. Counting convex subsets

For a type on `m` points the program builds, for every triple `a < b < c`, the bit mask `bad3[a][b][c]` of the points `d` for which `{a, b, c, d}` is not in convex position. Subsets are enumerated as increasing label sequences by depth-first search, keeping with the current set `S` (in convex position) the mask `allowed(S) = {y > max S : S ∪ {y} in convex position}`. When `x ∈ allowed(S)` is added,

    allowed(S ∪ {x}) = {y ∈ allowed(S) : y > x} ∖ ∪_{s < t in S} bad3[s][t][x].

This is correct: `S ∪ {x, y}` is in convex position iff its 4-subsets are, the 4-subsets without `y` are fine because `x ∈ allowed(S)`, those inside `S ∪ {y}` are fine because `y ∈ allowed(S)`, and the rest are `{s, t, x, y}` with `s < t` in `S`. Every convex set is reached exactly once, along its increasing sequence of labels, since all its prefixes are convex (hereditary). The program counts `c_k` for all `k`, and checks `c_1 = m`, `c_2 = C(m,2)`, `c_3 = C(m,3)`.

For the exact part (A) of section 3.2, the program enumerates at the node of `(i, j)` the sets `S ⊆ {0, …, i−1}` with `S ∪ {i, j, z}` in convex position, adding elements in decreasing order, with `allowed(S) = {y < min(S ∪ {i}) : S ∪ {y, i, j, z} in convex position}`. It starts from `allowed(∅) = {y < i : {y, i, j, z} convex}`, and when `x` (the largest element of `allowed(S)`) is added, it removes from `allowed(S) ∩ {y < x}` every `y` for which some 4-set `{y, x} ∪ {u, v}` with `{u, v} ⊂ S ∪ {i, j, z}` is not convex. These 4-sets are either 4-sets of `R` (`bad3`) or 4-sets `{y, x, w, z}` with `y < x < w ≤ j`, which were decided by (C4) at the pair `(x, w)`, not later than `(i, j)`; the program keeps their status in a mask `nb[x][w]` (bit `y` set iff `{y, x, w, z}` is not convex), written when `(x, w)` is assigned. The argument above for the increasing search applies unchanged, so each convex `S ∪ {i, j, z}` is reached exactly once.

At every leaf the program recounts all convex subsets of the new type with the full search above and stops with an error if the resulting score differs from the accumulated one; this never happened in any run.

The recount script `recount.py` uses a different method on integer coordinates: for every subset of at least 4 points it computes the convex hull (Andrew's monotone chain with exact integer cross products) and counts the subset iff all its points are hull vertices. It rejects inputs with three collinear points.

## 5. Canonical form and deduplication

A point `p` of a type is *extreme* if it does not lie inside the triangle of any three other points. Extreme points are mapped to extreme points by isomorphisms (section 1).

**Lemma 6.** If `p` is extreme and `σ ∈ {+1, −1}`, the relation `q ≺ r ⟺ σ χ(p, q, r) = +1` is a strict total order on the other points.

*Proof.* It is antisymmetric (alternation) and total (uniformity), so it is a tournament, and a tournament is transitive iff it has no 3-cycle. Suppose `q ≺ r ≺ s ≺ q`, that is `[p q r] = [p r s] = [p s q] = σ`. For the 4-set in the order `(p, q, r, s)`: `λ_q = −[p r s] = −σ`, `λ_r = [p q s] = −[p s q] = −σ`, `λ_s = −[p q r] = −σ`. Acyclicity forces `λ_p = +σ`, so `p` lies inside the triangle `q r s`, a contradiction. ∎

For an extreme `p` and a sign `σ`, let `ℓ_{p,σ}` send `p` to `0` and the other points, in `≺` order, to `1, …, m−1`, and let `χ^{p,σ}(ℓa, ℓb, ℓc) = σ χ(a, b, c)`. Its string `str(χ^{p,σ})` lists the triples `i < j < k` in lexicographic order with `1` for `+1` (counterclockwise) and `0` for `−1`. The canonical string is

    can(χ) = lexicographic minimum of str(χ^{p,σ}) over extreme p and σ = ±1.

**Lemma 7.** `can(χ) = can(χ')` iff `χ` and `χ'` are isomorphic.

*Proof.* (⇐) Let `χ'(πa, πb, πc) = ε χ(a, b, c)` for a bijection `π` and a sign `ε`. Then `p` is extreme in `χ` iff `πp` is extreme in `χ'`, and for `σ' = σε` the order around `πp` in `χ'` is `πq ≺' πr ⟺ σε χ'(πp, πq, πr) = σ χ(p, q, r) = +1`, the image of the order around `p`. So `ℓ'_{πp, σε} ∘ π = ℓ_{p,σ}`, and `χ'^{πp,σε}(ℓa, ℓb, ℓc) = σε · ε χ(a, b, c) = χ^{p,σ}(ℓa, ℓb, ℓc)`. The two families of candidate strings are equal, so their minima are. (⇒) `can(χ)` is the string of a labelled type isomorphic to `χ`, and likewise for `χ'`; equal strings are equal labelled types. ∎

The minimum exists if the type has an extreme point. The program does not assume this: if a type without extreme points ever occurred it would stop with an error (it never did). The ranks in `≺` are computed by counting predecessors, and the program also stops if they do not form a permutation, which Lemma 6 excludes.

Deduplication: level `m` is the set of canonical strings of the recorded types, sorted with duplicates removed. By Lemma 7 two recorded types give the same string iff they are isomorphic, so each class is stored once, as the labelled type `χ^{p,σ}` that gives its canonical string. That labelled type is the representative `R` of the next level. The lists written for sizes `N − 1` and `N` are these canonical strings (labels `1..m` in the specification correspond to `0..m−1` here).

`canon.py` implements the same canonical form separately in Python. Applied to the program's lists it must return them unchanged, and applied to randomly relabelled and reflected copies it must return the original strings; both are controls. Any other program's lists, in any labelling, can be passed through `canon.py` and compared as sets.

## 6. Usage

Compile (no other dependencies): `g++ -O3 -march=native -std=c++17 -pthread -o search search.cpp`.

    ./search N T threads outdir [break] [scalar] [nolookahead] [checklemma]
    ./search N none threads outdir            # no threshold: every class is kept
    ./search points FILE                      # integer coordinates "x y" per line: conv, c_k, canonical string
    ./search check FILE                       # 0/1 strings per line: validity, conv, canonical string
    python3 recount.py FILE...                # independent recount for integer point sets
    python3 canon.py LIST... > canonical.txt  # canonical forms, sorted, one per line
    bash controls.sh                          # all controls (THREADS=4 by default)
    bash run_main.sh 1156 1166 1167           # the main runs (THREADS=4)

`break` is one of `none`, `weight`, `threshold`, `extension`, `extension-first-pair`, `extension-last-pair`, `relations` (deliberately broken variants for the controls, section 7).

The program writes into `outdir`: `table.txt` (one line per size: kept classes, nodes of the backtracking, leaves reached, leaves passing the score test, seconds, peak RSS; then the histograms of `conv` at sizes `N−1` and `N`), `kept_m.bin` for every size (binary, used to resume: a rerun with the same arguments continues after the last complete size), and `kept_{N−1}.txt`, `kept_N.txt` (the canonical 0/1 strings, triples `i < j < k` in lexicographic order, `1` = counterclockwise). Before writing the two text lists, every listed type is re-verified from its string: all Grassmann–Plücker relations and acyclicity, canonicity of the string, a fresh count of `conv`, and the threshold.

## 7. Controls

All controls are run by `controls.sh`; its summary is `../logs/second/controls/summary.txt` and every run's full output is next to it. Results with the final program (4 threads):

| Control | Expected | Result |
|---|---|---|
| no threshold, kept classes for n = 4 … 9 | 2, 3, 16, 135, 3315, 158830 | 2, 3, 16, 135, 3315, 158830 (pass) |
| same with `scalar` checks | identical table | identical, including node counts (pass) |
| same with `checklemma` (Lemma 8 at every leaf) | no failure | no failure at any of the 1 513 276 leaves (pass) |
| N = 10, T = 244 | nothing at size 10 | 0 (pass) |
| N = 10, T = 245 | something | 2 classes, both with conv 245 (pass) |
| N = 11, T = 349 | nothing | 0 (pass) |
| N = 11, T = 350 | something | 5 classes, all with conv 350 (pass) |
| N = 12, T = 486 | 6 abstract types with 486 | 6 classes, all with conv 486 (pass) |
| N = 12, T = 486 with `scalar` | identical table | identical (pass) |
| N = 12, T = 486 and N = 13, T = 662 with `nolookahead` | same kept classes, leaves, passed | same (pass) |
| N = 13, T = 662 with `checklemma` | no failure | no failure (pass); size-13 histogram 661: 1, 662: 10 |
| N = 14, T = 886, histogram at size 14 | 884: 1, 885: 3, 886: 13 | 884: 1, 885: 3, 886: 13 (pass) |
| recount script vs search, 30 random integer sets of 8 … 15 points | equal `conv` and `c_k` | 30 of 30 equal; canonical strings also equal after a random relabelling (and reflection in about half the cases), in C++ and in `canon.py` (pass) |
| recount script on a set with three collinear points | rejected | rejected by both `recount.py` and `search points` (pass) |
| `canon.py` on the program's lists (sizes 8, 9, 10, 11, 12) | fixes every string; maps relabelled and reflected copies back | all 164 368 strings (pass) |

Controls that must fail (each must change some control above):

| Broken variant | Effect |
|---|---|
| `weight`: `C(N+1,k)` instead of `C(N,k)` in `W_m` (`m < N`) | N = 10, T = 245: nothing found (was 2); N = 11, T = 350: nothing (was 5); N = 12, T = 486: nothing (was 6) |
| `threshold`: keeps `conv < T` instead of `conv ≤ T` at size `N` | the same three controls find nothing |
| `extension`: drops the extensions in which the new point is extreme | unrestricted counts become 1, 1, 6, 49, 1178, 55239 |
| `extension-last-pair`: never tries `−1` for the last pair | unrestricted counts 2, 3, 15, 133, 3272, 157527; N = 10, T = 245 finds 1 class instead of 2 |

Two further deliberate breaks change nothing, and we report them as such: dropping the branch `χ(0, 1, z) = −1` (`extension-first-pair`) loses no class, because every class is still reached through another parent or another labelling; skipping the Grassmann–Plücker relations whose distinguished element is the new point (`relations`) also changes no count and produces no invalid type (all kept types pass the full axiom check), which is consistent with Las Vergnas' characterization of single-element extensions, where only the contractions at old elements matter. The search does not rely on this: the program keeps those relations.

## 8. Main runs (N = 15)

With the final program on 4 threads (`run_main.sh`; full output in `../logs/second/main/`, tables and lists in `../data/second/`; the run tables also give, per size, the backtracking nodes and the leaves passing the score test before deduplication). T = 1167 was stopped after size 12 (section 9).

Kept classes per size `m`:

| m | T = 1156 kept | published (iamtxena, T = 1156) | T = 1166 kept | T = 1167 kept |
|---:|---:|---:|---:|---:|
| 3 | 1 | | 1 | 1 |
| 4 | 1 | 1 | 1 | 1 |
| 5 | 1 | 1 | 1 | 1 |
| 6 | 5 | 5 | 5 | 5 |
| 7 | 26 | 26 | 31 | 31 |
| 8 | 228 | 228 | 265 | 265 |
| 9 | 2 675 | 2 675 | 2 873 | 2 873 |
| 10 | 27 086 | 27 086 | 39 716 | 40 894 |
| 11 | 190 939 | 190 939 | 381 478 | 414 683 |
| 12 | 491 451 | 491 451 | 1 775 076 | 1 996 742 |
| 13 | 165 618 | 165 618 | 1 971 764 | not run |
| 14 | 192 | 192 | 89 380 | not run |
| 15 | **0** | **0** | **0** | not run |

The T = 1156 counts agree with the published table (github.com/iamtxena/erdos-838-partial, README and write-up only; its code was not read) at every size. An earlier version of this program (without the bounds (B)–(D) of section 3.2, 8 threads) gave the same counts at every size (`../logs/second/main/n15_t1156_early_version_8threads.log`).

Histograms of `conv` at size 14:

| conv | 884 | 885 | 886 | 887 | 888 | 889 | 890 | 891 | 892 | 893 | 894 | 895 | 896 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| T = 1156 (192 classes) | 1 | 3 | 13 | 56 | 86 | 33 | | | | | | | |
| T = 1166 (89 380 classes) | 1 | 3 | 13 | 56 | 121 | 539 | 1197 | 2448 | 6282 | 12376 | 24475 | 30465 | 10827 |

(At size `N − 1` the kept classes are those with `W_14 ≤ X`, not those with small `conv`, so the two histograms differ above 887.)

Size 15: **T = 1156: no class. T = 1166: no class.** As it must (the kept sets can only grow with `T`), the T = 1156 size-14 list is contained in the T = 1166 one (checked: all 192 strings are in it). By the theorem of section 3.3, no abstract order type on 15 points, and hence no set of 15 points in general position, has at most 1166 convex subsets. So this search gives `f(15) ≥ 1167`.

The resumable state files of the stopped T = 1167 run are not included here.

Lists: `../data/second/n15_t1156/kept_14.txt` (192 lines), `../data/second/n15_t1166/kept_14.txt.xz` (89 380 lines, xz), and the empty size-15 lists `kept_15.txt`. Each line is the canonical string of section 5, of length C(14,3) = 364. Every listed type was re-verified by the program from its string (axioms, canonicity, conv), and `canon.py` fixes all 192 strings of the T = 1156 list and all 89 380 strings of the T = 1166 list, and maps randomly relabelled and reflected copies of every one of them back (`../logs/second/controls/canon_main_lists.log`).

## 9. Timings and memory

Compute machine, `taskset -c 0-7 nice -n 10`, 4 threads, other jobs sharing the cores; wall-clock time and peak resident memory from `/usr/bin/time -v`.

| Run | Wall clock | Peak RSS | Slowest sizes |
|---|---:|---:|---|
| N = 15, T = 1156 | 11 min 50 s | 0.43 GB | 13: 390 s, 14: 217 s |
| N = 15, T = 1166 | 1 h 20 min 43 s | 1.67 GB | 13: 1549 s, 14: 2853 s, 15: 215 s |
| N = 15, T = 1167, stopped after size 12 | 4 min 8 s | 1.29 GB | 12: 226 s |
| N = 14, T = 886 (control) | 6 min 21 s | 0.33 GB | 13: 227 s |
| all other controls together | about 4 min | < 0.2 GB | |

The specification asked for the three main runs to fit in about 2 hours on 4 threads. They do not: T = 1156 and T = 1166 together took 1 h 33 min, and the measured sizes of T = 1167 (12 % more classes than T = 1166 at size 12, 9 % more at size 11) give, by scaling the T = 1166 times size by size, about 30 min for size 13, about 60 to 65 min for size 14 and about 5 min for size 15, so about 1 h 40 min more (1 h 45 min for the whole run) and about 3 h 15 min for the three runs. T = 1167 was therefore stopped after size 12, as the specification asks.

## 10. Limitations

- Everything rests on the C++ search and on the proofs above; nothing is formally verified.
- The search is over abstract order types, so it proves lower bounds for point sets but its survivors need not be realizable.
- The run T = 1167 was not completed (section 9); the T = 1166 run alone gives `f(15) ≥ 1167`.
- The program was written and run by an AI (Claude, Anthropic); no human has reviewed it.
