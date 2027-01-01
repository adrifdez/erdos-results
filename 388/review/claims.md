# Claims to check: Erdős problem 388, block lengths (52, 4)

## Statement

Formal Conjectures, `ErdosProblems/388.lean`, concerns the solutions of

x(x+1)⋯(x+k−1) = y(y+1)⋯(y+l−1)

in positive integers, with the two blocks not overlapping. This note is about the case k = 52, l = 4.

Since y(y+1)(y+2)(y+3) = (y² + 3y + 1)² − 1, a solution with l = 4 gives a positive integer x with P_52(x) + 1 a perfect square, where P_52(x) = x(x+1)⋯(x+51).

## Claims

(A) For every integer x ≥ 1, P_52(x) + 1 is not a perfect square.

(B) Hence the equation x(x+1)⋯(x+51) = y(y+1)(y+2)(y+3) has no solution in positive integers x, y. In particular there is no solution with non-overlapping blocks.

## Context

Published results for other even k with l = 4, by other authors, which you may use as controls:
- k = 4: P_4(x) + 1 is a square for every x.
- k = 6: x = 2 is a solution (P_6(2) + 1 = 71²).
- k = 32, 36 and 40 have no solution (J. Martínez Llinares, erdosproblemaday.com submission j5kqki).
- k = 30, 34, 38, 42, 44 and 48 have no solution (A. Torres, erdosproblemaday.com submission k6o0o1; method and code at github.com/alextorres94/erdos-388). You may read his write-up for the method, but do not run his code: write your own.

## What to do

Try to refute (A) and (B). (A) needs an argument that every large x is excluded, together with a finite search for the rest. Build your own method, prove each step in writing, and check it with controls that must pass (the published cases above) and controls that must fail.
