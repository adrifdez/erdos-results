# Claims to check: Erdős problem 1191, ρ_36

## Definition

A Golomb ruler with n + 1 marks is a list of integers 0 = b_0 < b_1 < … < b_n whose positive differences b_j − b_i (i < j) are pairwise distinct. For n ≥ 1,

ρ_n = min over all Golomb rulers with n + 1 marks of max_{1≤k≤n} b_k / k².

This is the finite quantity Λ_n(0) of the erdosproblemaday.com report on problem 1191.

## Published values (for controls)

- ρ_n = 1 for 1 ≤ n ≤ 12.
- ρ_21 = ρ_22 = 147/128, ρ_23 = 94/81, ρ_24 = 341/288, ρ_25 = 695/576, ρ_26 = 206/169, ρ_27 = 149/121, ρ_28 = 61/49, ρ_29 = 495/392, ρ_30 = 185/144, ρ_31 = 1013/784, ρ_32 = 885/676, ρ_33 = 1112/841, ρ_34 = 1201/900.
- Published bounds for n = 36: 1134/841 < ρ_36 ≤ 722/529.

## Claim

**ρ_36 = 722/529** (≈ 1.364839).

That is: (a) the ruler below is a Golomb ruler with 37 marks and max_{1≤k≤36} b_k/k² = 722/529, attained at k = 23; and (b) no Golomb ruler with 37 marks has max_{1≤k≤36} b_k/k² < 722/529.

Witness (b_0 … b_36):

0 1 3 7 17 22 40 66 74 94 130 162 173 215 265 277 312 325 363 444 499 544 613 722 751 797 879 957 1037 1142 1183 1253 1369 1458 1534 1652 1764
