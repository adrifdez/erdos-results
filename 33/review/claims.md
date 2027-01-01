# Claims to check: Erdős problem 33, finite square completion, a(28) to a(31)

## Definitions

S = {m² : m ≥ 0} = {0, 1, 4, 9, 16, …}. For N ≥ 0, q(N) is the least size of a set D ⊆ [0, N] of integers with [0, N] ⊆ D + S, that is, every integer x with 0 ≤ x ≤ N can be written x = d + m² with d ∈ D and m ≥ 0. For k ≥ 1, a(k) = max{N : q(N) ≤ k}.

Known: a(1), …, a(27) = 1, 4, 6, 11, 14, 20, 25, 33, 40, 46, 55, 61, 70, 78, 90, 98, 113, 121, 134, 144, 160, 169, 187, 198, 218, 229, 247 (`data/known_values.txt`, published and refereed). They can serve as controls.

Published witnesses (`data/witnesses.txt`, format `k N d1,d2,…`): sets of k elements covering [0, N] for (k, N) = (27, 247), (28, 258), (29, 280), (30, 293), (31, 317).

## Claims

(A) q(259) > 28: no set D ⊆ [0, 259] with |D| ≤ 28 satisfies [0, 259] ⊆ D + S.

(B) q(281) > 29.

(C) q(294) > 30.

(D) q(318) > 31.

(E) q is nondecreasing in N, so each of (A)–(D) gives q(N) > k for every larger N.

(F) With the witnesses: a(28) = 258, a(29) = 280, a(30) = 293 and a(31) = 317.

## What to do

Try to refute (A)–(F). (A)–(D) need exhaustive searches. Build your own method and check it with controls that must pass (for example the known a(k)) and controls that must fail (for example deliberately broken versions). Check the witnesses yourself. If you cannot finish (D), say how far you got; (A)–(C) matter most, (C) above all.
