import argparse
import itertools
import math
import os
import subprocess
import sys
import tempfile


class Rejected(Exception):
    def __init__(self, code, detail):
        super().__init__(f"{code}: {detail}")
        self.code = code
        self.detail = detail


def is_prime(x):
    if x < 2:
        return False
    d = 2
    while d * d <= x:
        if x % d == 0:
            return False
        d += 1
    return True


def prime_factors(m):
    factors = []
    d = 2
    while d * d <= m:
        if m % d == 0:
            factors.append(d)
            while m % d == 0:
                m //= d
        d += 1
    if m > 1:
        factors.append(m)
    return frozenset(factors)


def parse_claim(path):
    claim = {"cuts": [], "witness": None}
    declared_cuts = None
    with open(path) as handle:
        for raw in handle:
            fields = raw.split()
            if not fields:
                continue
            key, values = fields[0], fields[1:]
            if key in ("n", "r", "M", "pi"):
                if len(values) != 1:
                    raise Rejected("format", f"bad line {raw.strip()!r}")
                claim[key] = int(values[0])
            elif key == "witness":
                claim["witness"] = [int(v) for v in values]
            elif key == "cuts":
                declared_cuts = int(values[0])
            elif key == "cut":
                claim["cuts"].append([int(v) for v in values])
            elif key == "stats":
                continue
            else:
                raise Rejected("format", f"unknown line {raw.strip()!r}")
    for key in ("n", "r", "M"):
        if key not in claim:
            raise Rejected("format", f"missing {key}")
    if claim["witness"] is None:
        raise Rejected("format", "missing witness")
    if declared_cuts is not None and declared_cuts != len(claim["cuts"]):
        raise Rejected("format", f"declared {declared_cuts} cuts, found {len(claim['cuts'])}")
    return claim


def max_cover_all_combinations(r, by_support):
    relevant = sorted(set().union(*by_support)) if by_support else []
    size = min(r, len(relevant))
    bits = {p: 1 << i for i, p in enumerate(relevant)}
    groups = [(sum(bits[p] for p in support), count) for support, count in by_support.items()]
    worst, worst_set, checked = -1, (), 0
    for chosen in itertools.combinations(relevant, size):
        mask = sum(bits[p] for p in chosen)
        covered = sum(count for support_mask, count in groups if support_mask & mask == support_mask)
        checked += 1
        if covered > worst:
            worst, worst_set = covered, chosen
    return worst, sorted(worst_set), checked


def max_cover_union_closure(r, by_support):
    containing = {}
    for support in by_support:
        for p in support:
            containing.setdefault(p, []).append(support)
    lonely = {p for p, supports in containing.items() if all(len(t) == 1 for t in supports)}
    singles = sorted(((by_support[frozenset([p])], p) for p in lonely), reverse=True)
    others = {t: c for t, c in by_support.items() if not (len(t) == 1 and next(iter(t)) in lonely)}
    family = {frozenset()}
    for support in others:
        family |= {u | support for u in family if len(u | support) <= r}
    worst, worst_set = -1, ()
    for union in family:
        free = min(r - len(union), len(singles))
        covered = sum(c for t, c in others.items() if t <= union) + sum(c for c, _ in singles[:free])
        if covered > worst:
            worst, worst_set = covered, sorted(union) + sorted(p for _, p in singles[:free])
    return worst, worst_set, len(family)


def check_witness(n, r, M, witness, combination_limit=3_000_000):
    if len(set(witness)) != len(witness):
        raise Rejected("witness-duplicate", "repeated element")
    if any(a < 1 or a > n for a in witness):
        raise Rejected("witness-range", "element outside 1..n")
    if len(witness) != M:
        raise Rejected("witness-size", f"witness has {len(witness)} elements, claimed M = {M}")
    by_support = {}
    for a in witness:
        support = prime_factors(a)
        if len(support) <= r:
            by_support[support] = by_support.get(support, 0) + 1
    relevant = len(set().union(*by_support)) if by_support else 0
    closure_worst, closure_set, family_size = max_cover_union_closure(r, by_support)
    info = {"relevant_primes": relevant, "unions_checked": family_size}
    worst, worst_set = closure_worst, closure_set
    if math.comb(relevant, min(r, relevant)) <= combination_limit:
        worst, worst_set, checked = max_cover_all_combinations(r, by_support)
        info["sets_checked"] = checked
        if worst != closure_worst:
            raise Rejected("internal", f"witness methods disagree: all sets {worst}, unions {closure_worst}")
    info["max_cover"] = worst
    if worst > r:
        raise Rejected("witness-violated", f"primes {list(worst_set)} cover {worst} > r = {r} elements")
    return info


def check_cuts(n, r, cuts):
    for cut in cuts:
        if len(cut) != r or len(set(cut)) != r:
            raise Rejected("cut-invalid", f"cut {cut} is not a set of exactly r = {r} primes")
        for p in cut:
            if not is_prime(p) or p > n:
                raise Rejected("cut-invalid", f"cut {cut} contains {p}, not a prime <= n")


class Cnf:
    def __init__(self, num_vars):
        self.num_vars = num_vars
        self.clauses = []

    def new_var(self):
        self.num_vars += 1
        return self.num_vars

    def add(self, literals):
        self.clauses.append(list(literals))

    def at_most(self, literals, k):
        m = len(literals)
        if k < 0:
            self.add([])
            return
        if m <= k:
            return
        if k == 0:
            for lit in literals:
                self.add([-lit])
            return
        s = [[self.new_var() for _ in range(k)] for _ in range(m - 1)]
        self.add([-literals[0], s[0][0]])
        for j in range(1, k):
            self.add([-s[0][j]])
        for i in range(1, m - 1):
            self.add([-literals[i], s[i][0]])
            self.add([-s[i - 1][0], s[i][0]])
            for j in range(1, k):
                self.add([-literals[i], -s[i - 1][j - 1], s[i][j]])
                self.add([-s[i - 1][j], s[i][j]])
            self.add([-literals[i], -s[i - 1][k - 1]])
        self.add([-literals[m - 1], -s[m - 2][k - 1]])

    def at_least(self, literals, k):
        self.at_most([-lit for lit in literals], len(literals) - k)

    def lex_greater_equal(self, left, right):
        equal_so_far = None
        for t, (a, b) in enumerate(zip(left, right)):
            guard = [] if equal_so_far is None else [-equal_so_far]
            self.add(guard + [a, -b])
            if t + 1 < len(left):
                equal_now = self.new_var()
                self.add(guard + [-a, -b, equal_now])
                self.add(guard + [a, b, equal_now])
                equal_so_far = equal_now

    def write(self, path):
        with open(path, "w") as handle:
            handle.write(f"p cnf {self.num_vars} {len(self.clauses)}\n")
            for clause in self.clauses:
                handle.write(" ".join(map(str, clause)) + " 0\n")


def interchangeable_prime_blocks(n, r, support):
    groups = {}
    for p in range(2, n + 1):
        if is_prime(p) and p * p > n:
            groups.setdefault(n // p, []).append(p)
    blocks = []
    for quotient, members in sorted(groups.items()):
        if len(members) < 2:
            continue
        rows = []
        for p in members:
            class_order = []
            elements_of = {}
            for u in range(1, quotient + 1):
                m = p * u
                if len(support[m]) > r:
                    continue
                key = support[m]
                if key not in elements_of:
                    class_order.append(key)
                    elements_of[key] = []
                elements_of[key].append(m)
            rows.append([m for key in class_order for m in elements_of[key]])
        blocks.append(rows)
    return blocks


def build_cnf(n, r, target, cuts, symmetry=True):
    support = {m: prime_factors(m) for m in range(1, n + 1)}
    cnf = Cnf(n)
    classes = {}
    for m in range(1, n + 1):
        if len(support[m]) > r:
            cnf.add([m])
        else:
            classes.setdefault(support[m], []).append(m)
    for members in classes.values():
        for smaller, larger in zip(members, members[1:]):
            cnf.add([-larger, smaller])
    if symmetry:
        for b in range(1, n + 1):
            for a in range(1, n + 1):
                if support[b] < support[a]:
                    cnf.add([-b, a])
        for rows in interchangeable_prime_blocks(n, r, support):
            for left, right in zip(rows, rows[1:]):
                if len(left) != len(right):
                    raise Rejected("internal", "interchangeable primes with different blocks")
                cnf.lex_greater_equal(left, right)
    for cut in cuts:
        chosen = set(cut)
        covered = [m for m in range(1, n + 1) if support[m] <= chosen]
        cnf.at_most(covered, r)
    cnf.at_least(list(range(1, n + 1)), target)
    return cnf


def run_cadical(cadical, cnf_path, proof_path, timeout):
    result = subprocess.run([cadical, "-q", cnf_path, proof_path], capture_output=True, text=True, timeout=timeout)
    if result.returncode == 10:
        raise Rejected("cnf-satisfiable", "CaDiCaL found an assignment: the cut list does not refute size M+1")
    if result.returncode != 20:
        raise Rejected("solver-error", f"CaDiCaL exit code {result.returncode}")


def run_drat_trim(drat_trim, cnf_path, proof_path, timeout):
    result = subprocess.run([drat_trim, cnf_path, proof_path, "-t", str(timeout)], capture_output=True, text=True)
    verdicts = [line.strip() for line in result.stdout.splitlines() if line.startswith("s ")]
    if verdicts != ["s VERIFIED"]:
        raise Rejected("proof-rejected", f"drat-trim said {verdicts or result.stdout[-300:]!r}")


def verify(path, workdir, cadical, drat_trim, proof=None, keep=False, timeout=3000, symmetry=True):
    claim = parse_claim(path)
    n, r, M = claim["n"], claim["r"], claim["M"]
    if n < 1 or r < 0:
        raise Rejected("format", "bad n or r")
    witness_info = check_witness(n, r, M, claim["witness"])
    check_cuts(n, r, claim["cuts"])
    report = {"n": n, "r": r, "M": M, "cuts": len(claim["cuts"]), **witness_info}
    if M + 1 > n:
        report["refutation"] = "trivial (M = n)"
        return report
    cnf = build_cnf(n, r, M + 1, claim["cuts"], symmetry)
    os.makedirs(workdir, exist_ok=True)
    stem = os.path.join(workdir, f"n{n:03d}_r{r:02d}")
    cnf_path = stem + ".cnf"
    cnf.write(cnf_path)
    proof_path = proof if proof is not None else stem + ".drat"
    try:
        if proof is None:
            run_cadical(cadical, cnf_path, proof_path, timeout)
        run_drat_trim(drat_trim, cnf_path, proof_path, timeout)
    finally:
        if not keep:
            for leftover in (cnf_path, stem + ".drat"):
                if os.path.exists(leftover):
                    os.remove(leftover)
    report["refutation"] = f"DRAT verified ({cnf.num_vars} vars, {len(cnf.clauses)} clauses)"
    return report


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("claims", nargs="+")
    parser.add_argument("--workdir", default=tempfile.gettempdir())
    parser.add_argument("--cadical", default="cadical")
    parser.add_argument("--drat-trim", default=os.environ.get("DRAT_TRIM", "drat-trim"))
    parser.add_argument("--proof")
    parser.add_argument("--keep", action="store_true")
    parser.add_argument("--timeout", type=int, default=3000)
    args = parser.parse_args()
    failures = 0
    for path in args.claims:
        try:
            report = verify(path, args.workdir, args.cadical, args.drat_trim, args.proof, args.keep, args.timeout)
            print("PASS", path, " ".join(f"{k}={v}" for k, v in report.items()), flush=True)
        except Rejected as rejection:
            failures += 1
            print("FAIL", path, rejection.code, rejection.detail, flush=True)
        except subprocess.TimeoutExpired:
            failures += 1
            print("FAIL", path, "timeout", "external tool exceeded the time limit", flush=True)
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
