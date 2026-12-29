# Claims to check: Erdős problem 352, Koizumi's lattice model

Problem #352 asks whether there is c > 0 such that every measurable A ⊆ ℝ² of measure at least c contains the vertices of a triangle of area 1. Koizumi (note at https://jkoizumi144.com/notes/erdos352.pdf, Theorem 2) reduces it to a lattice problem.

## Definition used

A set S ⊆ ℤ² is N-avoiding if every triple (p, q, r) of points of S, repetitions allowed, satisfies |area(p, q, r) − N| > diam(p, q, r). In integers: with A₂ = |det(q − p, r − p)| (twice the area) and D₂ the largest squared side length of the triple, the condition |A₂/2 − N| > √D₂ is (A₂ − 2N)² > 4·D₂. f(N) is the largest size of a finite N-avoiding set. Koizumi: #352 has a positive answer if and only if f(N) = O(N).

## Claims

f(N) for N = 1 … 66:

    1 4 4 7 9 10 12 14 16 18 21 23 24 26 28 32 32 34 38 39 41 44 45 48 52 52
    54 56 60 61 63 65 69 69 72 74 76 78 80 82 86 88 89 93 93 97 98 100 103 104
    108 109 112 114 116 120 121 124 126 128 129 132 134 137 139 141

(the first value is f(1), the last f(66)). The values for N ≤ 26 were already published; N = 27 … 66 are the new claims.

## Evidence offered

- `claims/witnesses.txt`: one line per N, `N f x_1 y_1 … x_f y_f`, an N-avoiding set of size f(N) (lower bounds).
- The upper bounds f(N) ≤ claimed value come from an exhaustive search (branch and bound) by two separately written programs, which agree. No code is given to you.

## What to try

Try to refute any claim. Anything that breaks one counts: a witness that is not N-avoiding (check every triple with repetition from the definition) or has fewer points than claimed; an N-avoiding set larger than claimed for some N (search for one, by any method); an exact value that your own exhaustive search, written from scratch, finds to be different (reproduce as many N as you can, as high as you can within a few hours); or a mismatch between the definition above and Koizumi's.
