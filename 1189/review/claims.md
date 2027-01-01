# Claims to check: Erdős problem 1189 (ii), irreducible covering systems with 28 moduli

## Definitions (as in Formal Conjectures, `ErdosProblems/1189.lean`)

A finite set M of integers is a covering set if every m ∈ M satisfies m > 1 and there are residues a_m (m ∈ M) such that every integer z satisfies z ≡ a_m (mod m) for some m ∈ M. The moduli are distinct, because M is a set.

M is irreducible if it is a covering set and no proper subset N ⊊ M is a covering set, where each N may choose its residues afresh.

m(k) = min { max M : M irreducible, |M| = k }.

Known: m(26) = 70 and m(27) = 72, with the witnesses in `data/controls_k26_k27.txt` (format `modulus:residue`). Both sets are irreducible and can serve as controls.

## The sets

W = the 31 divisors of 5040 in [2, 80]:

2 3 4 5 6 7 8 9 10 12 14 15 16 18 20 21 24 28 30 35 36 40 42 45 48 56 60 63 70 72 80

There are ten sets of 28 moduli: W∖{2,4,6}, and W∖{2,3,z} for z ∈ {4, 5, 6, 8, 9, 10, 15, 18, 20}.

## Claims

(A) None of these six sets is a covering set:
- W∖{2,4,6}
- W∖{2,3,4}
- W∖{2,3,5}
- W∖{2,3,6}
- W∖{2,3,8}
- W∖{2,3,10}

(B) Each of the other four sets, W∖{2,3,z} for z ∈ {9, 15, 18, 20}, has a proper subset of 27 moduli that is a covering set. The witnesses are in `data/witnesses_27.txt`, one covering system per line (format `modulus:residue`). Hence none of the four is irreducible.

(C) Reduction. Let S be an irreducible set with |S| = 28 and max S ≤ 83. Then S is one of the ten sets above. The argument behind the claim:

- Lemma 1. Let S be a covering set, L = lcm(S), p a prime with p^e ∥ L (e ≥ 1), and S_p = {n ∈ S : p^e | n}. If |S_p| < p, then S∖S_p is a covering set.
- Lemma 2. For y ≥ 2, start from T = {2, …, y}. While some prime p with p^e ∥ lcm(T) has fewer than p elements of T divisible by p^e, delete those elements. Call the result W(y). Then every irreducible S with max S = y satisfies S ⊆ W(y); in particular y ∈ W(y).
- Then enumerate every 28-subset S of W(y) with y = max S ∈ W(y), for y ≤ 83. Discard S if it violates the condition of Lemma 1, or if it properly contains a covering set. Use the coverings in `data/coverings_k28_y80.txt`, one system per line in `modulus:residue` format, taken from J. Beltran's public repository. Each one has to be verified before it is used.
- After that, nothing should survive with y < 80. With y = 80, exactly the ten sets above should survive. 81, 82 and 83 are not in their own W(y).

(D) Conclusion. From (A)–(C): there is no irreducible set of 28 moduli with maximum at most 83, so m(28) ≥ 84.

Claim (A) is the main one: it needs an exhaustive search.
