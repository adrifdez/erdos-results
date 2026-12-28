import os
import shutil
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check983

DRAT_TRIM = os.environ.get("DRAT_TRIM", "drat-trim")
WORK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "work_drop")


def drat_verdict(cnf_path, proof_path, core_path=None):
    command = [DRAT_TRIM, cnf_path, proof_path, "-t", "500"] + (["-c", core_path] if core_path else [])
    result = subprocess.run(command, capture_output=True, text=True)
    return [line.strip() for line in result.stdout.splitlines() if line.startswith("s ")]


def reachable(graph, start, goal, banned):
    stack, seen = [start], {start}
    while stack:
        node = stack.pop()
        if node == goal:
            return True
        for nxt in graph.get(node, ()):
            if (node, nxt) == banned or nxt in seen:
                continue
            seen.add(nxt)
            stack.append(nxt)
    return False


def main():
    os.makedirs(WORK, exist_ok=True)
    for claim_path in sys.argv[1:]:
        claim = check983.parse_claim(claim_path)
        n, r, M = claim["n"], claim["r"], claim["M"]
        stem = os.path.join(WORK, os.path.basename(claim_path).replace(".txt", ""))
        cnf = check983.build_cnf(n, r, M + 1, claim["cuts"])
        cnf_path, proof_path, core_path = stem + ".cnf", stem + ".drat", stem + "_core.cnf"
        cnf.write(cnf_path)
        subprocess.run(["cadical", "-q", "--binary=false", cnf_path, proof_path], capture_output=True)
        print(os.path.basename(claim_path), "intact:", drat_verdict(cnf_path, proof_path, core_path), flush=True)
        core = set()
        with open(core_path) as handle:
            for line in handle:
                if line.startswith("p") or not line.strip():
                    continue
                core.add(tuple(sorted(int(v) for v in line.split()[:-1])))
        support = {m: check983.prime_factors(m) for m in range(1, n + 1)}
        graph = {}
        for clause in cnf.clauses:
            if len(clause) == 2 and clause[0] < 0 < clause[1] and -clause[0] <= n and clause[1] <= n:
                graph.setdefault(-clause[0], []).append(clause[1])
        dominance = [c for c in cnf.clauses if len(c) == 2 and c[0] < 0 < c[1] and -c[0] <= n and c[1] <= n and support[-c[0]] < support[c[1]]]
        essential = [c for c in dominance if tuple(sorted(c)) in core and not reachable(graph, -c[0], c[1], (-c[0], c[1]))]
        print(f"  core dominance clauses not implied through other binary clauses: {len(essential)}", flush=True)
        outcomes = {}
        for target in essential[:12]:
            dropped = check983.Cnf(cnf.num_vars)
            dropped.clauses = [c for c in cnf.clauses if c != target]
            dropped_path = stem + "_drop.cnf"
            dropped.write(dropped_path)
            verdict = tuple(drat_verdict(dropped_path, proof_path))
            outcomes.setdefault(verdict, []).append(target)
        for verdict, targets in outcomes.items():
            print(f"  dropped one at a time, original proof -> {verdict}: {targets}", flush=True)
    shutil.rmtree(WORK, ignore_errors=True)


if __name__ == "__main__":
    main()
