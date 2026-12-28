# Task: independent exhaustive search

All graphs are simple and K4-free. α is the independence number, χ the chromatic number. An independent set of size s is written I_s.

**Question.** Is there a K4-free graph on 22 vertices with χ ≥ 7? Known: none on 21 vertices or fewer.

**Reduction.** Take G maximal K4-free (adding any edge creates a K4); adding edges does not lower χ. Two non-adjacent vertices then have two adjacent common neighbours, and at most one of them lies in a given independent set I. So in G − I every two non-adjacent vertices have a common neighbour: property (+). It is inherited by supergraphs on the same vertices. Removing I lowers χ by at most 1. Since R(4,4) = 18, α(G) ≥ 4.

- α(G) = 4. G − I_4 has 18 vertices, χ ≥ 6, α ≤ 4 and (+). It lies in a maximal K4-free graph M on the same 18 vertices, with χ ≥ 6 and α(M) = 4. M − I_4 = H has 14 vertices, χ ≥ 5, α ≤ 4 and (+). If α(H) = 4, H − I_4 = J has 10 vertices, χ ≥ 4 and α ≤ 4. If α(H) = 3, H is one of the (4,4;14) Ramsey graphs.
- α(G) = 5. G − I_5 has 17 vertices, χ ≥ 6, α ≤ 5 and (+); same idea, through 12 vertices.
- α(G) ≥ 6. G − I_6 has 16 vertices and χ ≥ 6.

So: list the graphs J, extend each by I_4 to all H, extend each H by I_4 to the maximal graphs M, remove edges from the M while (+), χ ≥ 6 and the bound on α hold, and extend the results by I_4 to maximal K4-free graphs with χ ≥ 7.

**Published figures for the 21-vertex case** (Zenodo 25513176), to validate against:

- 14,359 K4-free graphs on 9 vertices with χ ≥ 4 and α ≤ 4.
- 28,373,583 K4-free graphs on 13 vertices with χ ≥ 5, α ≤ 4 and (+), including those with α = 3, which come from the 1,184,231 (4,4;13) Ramsey graphs.
- 87 maximal K4-free graphs on 17 vertices with χ ≥ 6 and α = 4, besides the Paley graph.
- 1,292 graphs on 17 vertices with χ ≥ 6, α ≤ 4 and (+), Paley included; none extends to 21 vertices with χ ≥ 7.

**Size.** There are 694,057 graphs J and several 10^10 graphs H, so H cannot be stored: M must be produced from each H on the fly.
