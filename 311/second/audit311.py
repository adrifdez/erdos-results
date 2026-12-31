import json
import sys
from collections import Counter


def largest_prime_factors(n):
    table = [1] * (n + 1)
    for p in range(2, n + 1):
        if table[p] == 1:
            for k in range(p, n + 1, p):
                table[k] = p
    return table


def prime_power_at_most(p, n):
    power = p
    while power * p <= n:
        power *= p
    return power


class Setting:
    def __init__(self, n, bottom_limit, search_primes):
        self.n = n
        self.lpf = largest_prime_factors(n)
        self.primes = [p for p in range(2, n + 1) if self.lpf[p] == p]
        self.power = {p: prime_power_at_most(p, n) for p in self.primes}
        self.lcm = 1
        for p in self.primes:
            self.lcm *= self.power[p]
        self.bottom_lcm = 1
        for p in self.primes:
            if p <= bottom_limit:
                self.bottom_lcm *= self.power[p]
        self.cofactor = self.lcm // self.bottom_lcm
        self.group = {p: [k for k in range(1, n + 1) if self.lpf[k] == p] for p in self.primes}
        self.search = list(search_primes)
        self.split = [p for p in self.primes if p > bottom_limit and p not in self.search]
        self.split_modulus = 1
        for p in self.split:
            self.split_modulus *= self.power[p]
        self.bottom_members = [k for k in range(1, n + 1) if self.lpf[k] <= bottom_limit]
        self.bottom_total = sum(self.bottom_lcm // k for k in self.bottom_members)
        search_set = set(self.search)
        self.doubles = sorted(
            k for k in range(1, n + 1)
            if self.lpf[k] in search_set and any(k % q == 0 for q in self.search if q < self.lpf[k])
        )

    def separable(self, q):
        return all(not (k % q == 0 and self.lpf[k] > q) for k in range(1, self.n + 1))

    def class_table(self, q, forced_in, forced_out):
        modulus = self.power[q]
        states = {0: (0, 0)}
        for member in self.group[q]:
            term = self.lcm // member
            if member in forced_out:
                continue
            updated = {} if member in forced_in else dict(states)
            for residue, (low, high) in states.items():
                key = (residue + term) % modulus
                candidate = (low + term, high + term)
                if key in updated:
                    old = updated[key]
                    updated[key] = (min(old[0], candidate[0]), max(old[1], candidate[1]))
                else:
                    updated[key] = candidate
            states = updated
        return states


def audit_row(row, counts):
    setting = Setting(row["N"], row["bottom_limit"], row["search_primes"])
    assert setting.doubles == sorted(row["doubles"]), ("doubles differ", setting.doubles, row["doubles"])
    assignment_order = row["doubles"]
    for q in setting.split:
        assert setting.separable(q), ("split prime not separable", q)
    difference = int(row["D"])
    width = int(row["W"])
    chosen_split = row["X"]
    assert 0 < abs(difference) <= width
    for x in chosen_split:
        assert setting.lpf[x] in setting.split
    split_sum = sum(setting.lcm // x for x in chosen_split)
    assert (difference - split_sum) % setting.split_modulus == 0, "candidate violates split congruence"
    remainder = setting.lcm + difference - split_sum
    reasons = row["reasons"]
    if reasons == "N":
        assert remainder < 0
        counts["N"] += 1
        return
    double_set = set(setting.doubles)
    if reasons == "F":
        involved = set()
        for d in setting.doubles:
            involved.add(setting.lpf[d])
            involved.update(q for q in setting.search if d % q == 0)
        free_levels = [q for q in setting.search if q not in involved]
        assert any(
            remainder % setting.power[q] not in setting.class_table(q, set(), set()) for q in free_levels
        ), "fixed-level emptiness not confirmed"
        counts["F"] += 1
        return
    assert len(reasons) == 2 ** len(assignment_order), "one reason per doubles assignment expected"
    for assignment, reason in enumerate(reasons):
        chosen = {d for i, d in enumerate(assignment_order) if (assignment >> i) & 1}
        tables = {}
        classes = {}
        for q in setting.search:
            adjusted = remainder - sum(setting.lcm // d for d in chosen if d % q == 0 and setting.lpf[d] > q)
            members = set(setting.group[q])
            forced_in = chosen & members
            forced_out = (double_set - chosen) & members
            tables[q] = setting.class_table(q, forced_in, forced_out)
            classes[q] = adjusted % setting.power[q]
        empty = [q for q in setting.search if classes[q] not in tables[q]]
        if reason == "E":
            assert empty, ("empty class not confirmed", row["N"], assignment)
            counts["E"] += 1
        elif reason == "B":
            assert not empty
            low = sum(tables[q][classes[q]][0] for q in setting.search)
            high = sum(tables[q][classes[q]][1] for q in setting.search) + setting.cofactor * setting.bottom_total
            assert remainder < low or remainder > high, "bound violation not confirmed"
            counts["B"] += 1
        else:
            assert not empty, "program searched an assignment with an empty class"
            counts[reason] += 1


def main():
    stride = int(sys.argv[2]) if len(sys.argv) > 2 else 1
    counts = Counter()
    rows = 0
    for index, line in enumerate(open(sys.argv[1])):
        if not line.strip() or index % stride:
            continue
        audit_row(json.loads(line), counts)
        rows += 1
    print("audited rows", rows, "confirmed", dict(counts))


if __name__ == "__main__":
    main()
