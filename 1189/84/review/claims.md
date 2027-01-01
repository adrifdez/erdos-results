# Claims to check: Erdős problem 1189 (ii), an irreducible covering set of 28 moduli with largest modulus 84

## Definitions (as in Formal Conjectures, `ErdosProblems/1189.lean`)

A finite set M of integers is a covering set if every m ∈ M satisfies m > 1 and there are residues a_m (m ∈ M) such that every integer z satisfies z ≡ a_m (mod m) for some m ∈ M. The moduli are distinct, because M is a set.

M is irreducible if it is a covering set and no proper subset N ⊊ M is a covering set, where each N may choose its residues afresh.

m(k) = min { max M : M irreducible, |M| = k }.

Known: m(26) = 70 and m(27) = 72, with the witnesses in `data/controls_k26_k27.txt` (format `modulus:residue`). Both sets are irreducible and can serve as controls.

## The set

S = the 32 divisors of 5040 in [2, 84], minus {2, 4, 8, 12}. That is, the 28 moduli

3 5 6 7 9 10 14 15 16 18 20 21 24 28 30 35 36 40 42 45 48 56 60 63 70 72 80 84

## Claims

(E) S is a covering set. Residues are in `data/covering_y84.txt` (format `modulus:residue`).

(F) For each of the 28 moduli s ∈ S, the set S∖{s} of 27 moduli is not a covering set, for any choice of residues.

(G) Hence S is irreducible, so m(28) ≤ 84.

(H) Claims (A)–(D) in `claims.md` give m(28) ≥ 84. With (G): m(28) = 84.

## What to do

Try to refute (E)–(G). (F) is the claim that needs a search. Build your own method and check it with controls that must pass and controls that must fail. You may also re-examine (H), that is, whether (A)–(D) together with (G) really give m(28) = 84.
