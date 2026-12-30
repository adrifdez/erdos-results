import json
import subprocess
import sys
import time
from fractions import Fraction
from math import prod


def primes_up_to(n):
    return [q for q in range(2, n + 1) if all(q % d for d in range(2, int(q**0.5) + 1))]


def covers(n_max, residues):
    return all(any(n % p == a % p for p, a in residues.items()) for n in range(1, n_max + 1))


def reciprocal_sum(primes):
    return sum((Fraction(1, p) for p in primes), Fraction(0))


class Oracle:
    def __init__(self, binary, n_max, thresholds=()):
        self.process = subprocess.Popen(
            [binary, str(n_max), *map(str, thresholds)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, bufsize=1
        )
        self.queries = 0
        self.seconds = 0.0

    def query(self, excluded, conflict_limit=None):
        started = time.time()
        if conflict_limit is not None:
            self.process.stdin.write(f"L {conflict_limit}\n")
            self.process.stdin.flush()
            self.process.stdout.readline()
        self.process.stdin.write("Q " + " ".join(map(str, sorted(excluded))) + "\n")
        self.process.stdin.flush()
        reply = self.process.stdout.readline().split()
        self.queries += 1
        elapsed = time.time() - started
        self.seconds += elapsed
        if reply[0] == "SAT":
            residues = {int(t.split(":")[0]): int(t.split(":")[1]) for t in reply[1:]}
            return "SAT", residues, elapsed
        if reply[0] == "UNSAT":
            return "UNSAT", {int(t) for t in reply[1:]}, elapsed
        return "UNKNOWN", None, elapsed

    def close(self):
        self.process.stdin.write("X\n")
        self.process.stdin.flush()
        self.process.wait()


def prune_redundant(n_max, residues):
    kept = dict(residues)
    for p in sorted(residues, key=lambda q: q):
        trial = {q: a for q, a in kept.items() if q != p}
        if trial and covers(n_max, trial):
            kept = trial
    return kept


class Search:
    def __init__(self, n_max, oracle, budget, log):
        self.n_max = n_max
        self.oracle = oracle
        self.primes = primes_up_to(n_max)
        self.index = {p: i for i, p in enumerate(self.primes)}
        self.common = prod(self.primes)
        self.weight = [self.common // p for p in self.primes]
        self.budget = budget
        self.cores = []
        self.best = None
        self.log = log

    def mask_of(self, primes):
        return sum(1 << self.index[p] for p in primes)

    def primes_of(self, mask):
        return [p for i, p in enumerate(self.primes) if mask >> i & 1]

    def under_budget(self, total_weight):
        if self.budget is None:
            return True
        return Fraction(total_weight, self.common) < self.budget

    def mask_weight(self, mask):
        return sum(w for i, w in enumerate(self.weight) if mask >> i & 1)

    def find_hitting_set(self):
        cores = self.cores
        weights = self.weight
        bits_by_weight = sorted(range(len(self.primes)), key=lambda i: weights[i])

        def recurse(chosen, chosen_weight, forbidden):
            target = None
            target_size = None
            lower_bound = 0
            for core in cores:
                if core & chosen:
                    continue
                available = core & ~forbidden
                if available == 0:
                    return None
                size = available.bit_count()
                cheapest = min(weights[i] for i in bits_by_weight if available >> i & 1)
                lower_bound = max(lower_bound, cheapest)
                if target is None or size < target_size:
                    target, target_size = available, size
            if target is None:
                return chosen
            if not self.under_budget(chosen_weight + lower_bound):
                return None
            for i in bits_by_weight:
                if not target >> i & 1:
                    continue
                if self.under_budget(chosen_weight + weights[i]):
                    found = recurse(chosen | 1 << i, chosen_weight + weights[i], forbidden)
                    if found is not None:
                        return found
                forbidden |= 1 << i
            return None

        return recurse(0, 0, 0)

    def extend_to_maximal(self, mask):
        total = self.mask_weight(mask)
        for i in range(len(self.primes)):
            if mask >> i & 1:
                continue
            if self.under_budget(total + self.weight[i]):
                mask |= 1 << i
                total += self.weight[i]
        return mask

    def record_cover(self, residues, source):
        pruned = prune_redundant(self.n_max, residues)
        assert covers(self.n_max, pruned)
        value = reciprocal_sum(pruned)
        if self.budget is None or value < self.budget:
            self.best = {"value": value, "residues": pruned, "source": source}
            self.budget = value
            self.log({"event": "improved", "N": self.n_max, "value": str(value), "decimal": f"{float(value):.12f}",
                      "P": sorted(pruned), "residues": sorted(pruned.items())})
            return True
        return False

    def minimize_core(self, core, conflict_limit):
        core = set(core)
        for p in sorted(core, reverse=True):
            if p not in core:
                continue
            trial = core - {p}
            status, payload, _ = self.oracle.query(trial, conflict_limit)
            if status == "UNSAT":
                core = set(payload)
            elif status == "SAT":
                self.record_cover(payload, "minimize")
        return core

    def run(self, conflict_limit_minimize=20000):
        started = time.time()
        while True:
            hitting = self.find_hitting_set()
            if hitting is None:
                break
            candidate = self.extend_to_maximal(hitting)
            excluded = set(self.primes) - set(self.primes_of(candidate))
            status, payload, elapsed = self.oracle.query(excluded)
            if status == "SAT":
                self.record_cover(payload, "main")
                continue
            if status != "UNSAT":
                raise RuntimeError("main query returned UNKNOWN")
            core = self.minimize_core(payload, conflict_limit_minimize) if payload else set()
            self.cores.append(self.mask_of(core))
            self.log({"event": "core", "N": self.n_max, "core": sorted(core), "main_seconds": round(elapsed, 3),
                      "candidate_omitted": sorted(excluded), "cores": len(self.cores),
                      "queries": self.oracle.queries, "elapsed": round(time.time() - started, 1)})
            if not core:
                break
        return time.time() - started


def default_thresholds(n_max):
    return sorted({n_max // k for k in range(2, 9)})


def main():
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument("binary")
    parser.add_argument("n_max", type=int)
    parser.add_argument("--budget", default=None)
    parser.add_argument("--log", default=None)
    parser.add_argument("--thresholds", default="none")
    parser.add_argument("--minimize-limit", type=int, default=20000)
    args = parser.parse_args()
    binary = args.binary
    n_max = args.n_max
    budget = Fraction(args.budget) if args.budget else None
    if args.thresholds == "auto":
        thresholds = default_thresholds(n_max)
    elif args.thresholds == "none":
        thresholds = []
    else:
        thresholds = [int(t) for t in args.thresholds.split(",")]
    log_file = open(args.log, "a") if args.log else None

    def log(record):
        line = json.dumps(record)
        if log_file:
            log_file.write(line + "\n")
            log_file.flush()

    oracle = Oracle(binary, n_max, thresholds)
    initial_budget = budget
    log({"event": "start", "N": n_max, "budget": None if budget is None else str(budget)})
    search = Search(n_max, oracle, budget, log)
    seconds = search.run(args.minimize_limit)
    oracle.close()
    summary = {
        "event": "done",
        "N": n_max,
        "initial_budget": None if initial_budget is None else str(initial_budget),
        "found_below_initial": search.best is not None,
        "mu": None if search.best is None else str(search.best["value"]),
        "mu_decimal": None if search.best is None else f"{float(search.best['value']):.12f}",
        "P": None if search.best is None else sorted(search.best["residues"]),
        "residues": None if search.best is None else sorted(search.best["residues"].items()),
        "cores": [search.primes_of(c) for c in search.cores],
        "queries": oracle.queries,
        "solver_seconds": round(oracle.seconds, 2),
        "seconds": round(seconds, 2),
    }
    log(summary)
    print(json.dumps({k: v for k, v in summary.items() if k != "cores"} | {"n_cores": len(summary["cores"])}))


if __name__ == "__main__":
    main()
