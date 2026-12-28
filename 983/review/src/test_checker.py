import itertools
import os
import random
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check983

CADICAL = "cadical"
DRAT_TRIM = os.environ.get("DRAT_TRIM", "drat-trim")
WORK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "work")


def factor_set(m):
    return check983.prime_factors(m)


def primes_up_to(n):
    return [p for p in range(2, n + 1) if check983.is_prime(p)]


def is_valid(n, r, elements):
    line = f"x {n} {r} {len(elements)} {len(elements)} " + " ".join(map(str, sorted(elements))) + "\n"
    result = subprocess.run(["./witness_brute"], input=line, capture_output=True, text=True)
    return " GOOD" in result.stdout


def solve(cnf, assumptions=(), proof=None):
    os.makedirs(WORK, exist_ok=True)
    path = os.path.join(WORK, f"t{os.getpid()}.cnf")
    extra = check983.Cnf(cnf.num_vars)
    extra.clauses = cnf.clauses + [[lit] for lit in assumptions]
    extra.write(path)
    result = subprocess.run([CADICAL, "-q", path] + ([proof] if proof else []), capture_output=True, text=True)
    model = set()
    if result.returncode == 10:
        for line in result.stdout.splitlines():
            if line.startswith("v "):
                for token in line.split()[1:]:
                    value = int(token)
                    if value > 0:
                        model.add(value)
    return result.returncode, model, path


def drat(cnf_path, proof_path):
    result = subprocess.run([DRAT_TRIM, cnf_path, proof_path, "-t", "500"], capture_output=True, text=True)
    return [line.strip() for line in result.stdout.splitlines() if line.startswith("s ")]


def canonical(n, r, elements):
    support = {m: factor_set(m) for m in range(1, n + 1)}
    chosen = set(elements) | {m for m in range(1, n + 1) if len(support[m]) > r}
    changed = True
    while changed:
        changed = False
        for b in sorted(chosen):
            for a in range(1, n + 1):
                if a not in chosen and support[b] < support[a]:
                    chosen = (chosen - {b}) | {a}
                    changed = True
                    break
            if changed:
                break
    large = [p for p in primes_up_to(n) if p * p > n]
    groups = {}
    for p in large:
        groups.setdefault(n // p, []).append(p)
    for quotient, members in groups.items():
        if len(members) < 2:
            continue
        cofactor_classes = []
        for u in range(1, quotient + 1):
            key = factor_set(u)
            if key not in cofactor_classes:
                cofactor_classes.append(key)

        def counts(p):
            return tuple(sum(1 for u in range(1, quotient + 1) if factor_set(u) == key and p * u in chosen and len(support[p * u]) <= r) for key in cofactor_classes)

        ranked = sorted(members, key=counts, reverse=True)
        old = {p: {u for u in range(1, quotient + 1) if p * u in chosen} for p in members}
        for p in members:
            for u in range(1, quotient + 1):
                chosen.discard(p * u)
        for target, source in zip(members, ranked):
            for u in old[source]:
                chosen.add(target * u)
    classes = {}
    for m in range(1, n + 1):
        if len(support[m]) <= r:
            classes.setdefault(support[m], []).append(m)
    for key, members in classes.items():
        count = sum(1 for m in members if m in chosen)
        for m in members:
            chosen.discard(m)
        for m in members[:count]:
            chosen.add(m)
    return chosen


def load_claim(path):
    return check983.parse_claim(path)


def model_set(model, n):
    return {m for m in range(1, n + 1) if m in model}


def test_size_m(paths):
    for path in paths:
        claim = load_claim(path)
        n, r, M = claim["n"], claim["r"], claim["M"]
        cnf = check983.build_cnf(n, r, M, claim["cuts"])
        status, model, _ = solve(cnf)
        chosen = model_set(model, n)
        valid = is_valid(n, r, chosen) if status == 10 else None
        canon = canonical(n, r, claim["witness"])
        canon_valid = is_valid(n, r, canon)
        canon_status, _, _ = solve(cnf, [m if m in canon else -m for m in range(1, n + 1)])
        print(f"SIZE-M {os.path.basename(path)} status={status} model_size={len(chosen)} model_valid={valid} canonical_size={len(canon)} canonical_valid={canon_valid} canonical_accepted={canon_status == 10}", flush=True)


def test_no_symmetry(paths):
    for path in paths:
        claim = load_claim(path)
        n, r, M = claim["n"], claim["r"], claim["M"]
        if M + 1 > n:
            continue
        cnf = check983.build_cnf(n, r, M + 1, claim["cuts"], symmetry=False)
        status, model, _ = solve(cnf)
        chosen = model_set(model, n)
        valid = is_valid(n, r, chosen) if status == 10 else None
        print(f"NO-SYMMETRY {os.path.basename(path)} status={status} model_size={len(chosen)} model_valid={valid}", flush=True)


def all_cuts(n, r):
    primes = primes_up_to(n)
    size = min(r, len(primes))
    return [list(c) for c in itertools.combinations(primes, size)]


def test_full_cut_list(first, last, rows):
    for n in range(first, last + 1):
        r = 0
        while (n, r) in rows:
            M = rows[(n, r)]
            cuts = all_cuts(n, r)
            if r > len(primes_up_to(n)):
                break
            verdicts = []
            for target in (M, M + 1):
                if target > n:
                    verdicts.append("trivial")
                    continue
                status, model, _ = solve(check983.build_cnf(n, r, target, cuts))
                verdicts.append({10: "SAT", 20: "UNSAT"}.get(status, str(status)))
            print(f"FULL n={n} r={r} M={M} cuts={len(cuts)} size_M={verdicts[0]} size_M+1={verdicts[1]}", flush=True)
            r += 1


def random_valid_set(n, r, rng):
    order = list(range(1, n + 1))
    rng.shuffle(order)
    chosen = []
    for m in order:
        if is_valid_fast(n, r, chosen + [m]):
            chosen.append(m)
    return chosen


def is_valid_fast(n, r, elements):
    primes = primes_up_to(n)
    supports = [factor_set(a) for a in elements]
    relevant = sorted(set().union(*[s for s in supports if len(s) <= r])) if supports else []
    size = min(r, len(relevant))
    for chosen in itertools.combinations(relevant, size):
        chosen = set(chosen)
        if sum(1 for s in supports if s <= chosen) > r:
            return False
    return True


def test_random_canonical(first, last, trials, seed):
    rng = random.Random(seed)
    failures = 0
    total = 0
    for n in range(first, last + 1):
        for r in range(1, 5):
            if r > len(primes_up_to(n)):
                continue
            for _ in range(trials):
                elements = random_valid_set(n, r, rng)
                keep = rng.randint(max(1, len(elements) // 2), len(elements))
                elements = rng.sample(elements, keep)
                canon = canonical(n, r, elements)
                total += 1
                ok_valid = is_valid_fast(n, r, sorted(canon))
                ok_size = len(canon) >= len(elements)
                cnf = check983.build_cnf(n, r, len(elements), [])
                status, _, _ = solve(cnf, [m if m in canon else -m for m in range(1, n + 1)])
                if not (ok_valid and ok_size and status == 10):
                    failures += 1
                    print(f"RANDOM-FAIL n={n} r={r} set={sorted(elements)} canon={sorted(canon)} valid={ok_valid} size={ok_size} status={status}", flush=True)
    print(f"RANDOM total={total} failures={failures}", flush=True)


def main():
    mode = sys.argv[1]
    if mode == "size-m":
        test_size_m(sys.argv[2:])
    elif mode == "no-symmetry":
        test_no_symmetry(sys.argv[2:])
    elif mode == "full":
        rows = {}
        with open(sys.argv[4]) as handle:
            for line in handle:
                parts = line.split()
                rows[(int(parts[1]), int(parts[2]))] = int(parts[3])
        test_full_cut_list(int(sys.argv[2]), int(sys.argv[3]), rows)
    elif mode == "random":
        test_random_canonical(int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4]), int(sys.argv[5]))


if __name__ == "__main__":
    main()
