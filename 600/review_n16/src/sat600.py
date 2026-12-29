import argparse
import json
import os
import subprocess
import sys
import tempfile
import time
from itertools import combinations
from multiprocessing import Pool

CADICAL = os.environ.get("CADICAL", "cadical")
DRAT_TRIM = os.environ.get("DRAT_TRIM", "drat-trim")
GENG = "nauty-geng"


class Formula:
    def __init__(self):
        self.variable_count = 0
        self.clauses = []
        self.trivially_unsat = False

    def new_var(self):
        self.variable_count += 1
        return self.variable_count

    def add(self, literals):
        simplified = []
        for literal in literals:
            if literal is True:
                return
            if literal is False:
                continue
            simplified.append(literal)
        if not simplified:
            self.trivially_unsat = True
        self.clauses.append(simplified)

    def write(self, path):
        with open(path, "w") as handle:
            handle.write(f"p cnf {self.variable_count} {len(self.clauses)}\n")
            for clause in self.clauses:
                handle.write(" ".join(map(str, clause)) + " 0\n")


def negate(literal):
    if literal is True:
        return False
    if literal is False:
        return True
    return -literal


def conjunction(formula, literals):
    if any(literal is False for literal in literals):
        return False
    free = [literal for literal in literals if literal is not True]
    if not free:
        return True
    if len(free) == 1:
        return free[0]
    output = formula.new_var()
    for literal in free:
        formula.add([-output, literal])
    formula.add([output] + [-literal for literal in free])
    return output


def at_most(formula, literals, bound):
    true_count = sum(1 for literal in literals if literal is True)
    free = [literal for literal in literals if literal is not True and literal is not False]
    bound -= true_count
    if bound < 0:
        formula.add([])
        return
    if len(free) <= bound:
        return
    if bound == 0:
        for literal in free:
            formula.add([-literal])
        return
    count = len(free)
    registers = [[formula.new_var() for _ in range(bound)] for _ in range(count - 1)]
    formula.add([-free[0], registers[0][0]])
    for j in range(1, bound):
        formula.add([-registers[0][j]])
    for i in range(1, count - 1):
        formula.add([-free[i], registers[i][0]])
        formula.add([-registers[i - 1][0], registers[i][0]])
        for j in range(1, bound):
            formula.add([-free[i], -registers[i - 1][j - 1], registers[i][j]])
            formula.add([-registers[i - 1][j], registers[i][j]])
        formula.add([-free[i], -registers[i - 1][bound - 1]])
    formula.add([-free[count - 1], -registers[count - 2][bound - 1]])


def at_least(formula, literals, bound):
    at_most(formula, [negate(literal) for literal in literals], len(literals) - bound)


def lex_leq(formula, left, right):
    equal_so_far = True
    for index, (a, b) in enumerate(zip(left, right)):
        formula.add([negate(equal_so_far), negate(a), b])
        if index == len(left) - 1:
            break
        following = formula.new_var()
        formula.add([negate(equal_so_far), a, b, following])
        formula.add([negate(equal_so_far), negate(a), negate(b), following])
        equal_so_far = following


def parse_graph6(text):
    n = ord(text[0]) - 63
    bits = []
    for character in text[1:]:
        value = ord(character) - 63
        bits.extend((value >> (5 - s)) & 1 for s in range(6))
    edges = set()
    index = 0
    for j in range(1, n):
        for i in range(j):
            if bits[index]:
                edges.add((i, j))
            index += 1
    return n, edges


def build(n, k, m, delta, neighbourhood_edges, symmetry=True, neighbourhood_degrees=None):
    formula = Formula()
    edge = {}
    neighbours = range(1, delta + 1)
    for i, j in combinations(range(n), 2):
        if i == 0:
            edge[(i, j)] = j <= delta
        elif neighbourhood_edges is not None and i <= delta and j <= delta:
            edge[(i, j)] = (i - 1, j - 1) in neighbourhood_edges
        else:
            edge[(i, j)] = formula.new_var()

    def x(a, b):
        return edge[(a, b) if a < b else (b, a)]

    triangle = {}
    for a, b, c in combinations(range(n), 3):
        triangle[(a, b, c)] = conjunction(formula, [x(a, b), x(a, c), x(b, c)])

    def t(a, b, c):
        return triangle[tuple(sorted((a, b, c)))]

    for a, b in combinations(range(n), 2):
        through = [t(a, b, c) for c in range(n) if c != a and c != b]
        formula.add([negate(x(a, b))] + through)
        at_most(formula, through, k)
    for v in range(n):
        at_most(formula, [x(v, w) for w in range(n) if w != v], delta)
    at_least(formula, list(edge.values()), m)
    if neighbourhood_degrees is not None:
        for u, required in zip(neighbours, neighbourhood_degrees):
            inside = [x(u, w) for w in neighbours if w != u]
            at_most(formula, inside, required)
            at_least(formula, inside, required)
    if symmetry:
        outside = list(range(delta + 1, n))
        for a, b in zip(outside, outside[1:]):
            lex_leq(formula, [x(a, u) for u in neighbours], [x(b, u) for u in neighbours])
    return formula, edge


def triangle_profile(n, edges):
    adjacency = [set() for _ in range(n)]
    for a, b in edges:
        adjacency[a].add(b)
        adjacency[b].add(a)
    return [len(adjacency[a] & adjacency[b]) for a, b in edges]


def verify_graph(n, k, m, edges):
    if len(edges) < m:
        return False
    if any(a == b or not (0 <= a < n and 0 <= b < n) for a, b in edges):
        return False
    profile = triangle_profile(n, edges)
    return all(1 <= value <= k for value in profile)


def solve_case(case):
    n, k, m, delta, graph6, workdir, keep = case
    neighbourhood_edges = None
    neighbourhood_degrees = None
    if graph6 is not None and graph6.startswith("deg:"):
        neighbourhood_degrees = [int(token) for token in graph6[4:].split(",")]
        assert len(neighbourhood_degrees) == delta
    elif graph6 is not None:
        size, neighbourhood_edges = parse_graph6(graph6)
        assert size == delta
    started = time.time()
    formula, edge = build(n, k, m, delta, neighbourhood_edges, neighbourhood_degrees=neighbourhood_degrees)
    handle, cnf_path = tempfile.mkstemp(suffix=".cnf", dir=workdir)
    os.close(handle)
    proof_path = cnf_path[:-4] + ".drat"
    formula.write(cnf_path)
    result = {"n": n, "k": k, "m": m, "delta": delta, "H": graph6, "vars": formula.variable_count, "clauses": len(formula.clauses)}
    solver = subprocess.run([CADICAL, "-q", cnf_path, proof_path], capture_output=True, text=True)
    result["solve_seconds"] = round(time.time() - started, 3)
    if solver.returncode == 10:
        values = set()
        for line in solver.stdout.splitlines():
            if line.startswith("v "):
                values.update(int(token) for token in line.split()[1:] if token != "0")
        graph_edges = sorted(pair for pair, literal in edge.items() if literal is True or (literal is not False and literal in values))
        result["status"] = "SAT"
        result["edges"] = graph_edges
        result["verified"] = verify_graph(n, k, m, graph_edges)
    elif solver.returncode == 20:
        checker = subprocess.run([DRAT_TRIM, cnf_path, proof_path, "-w"], capture_output=True, text=True)
        verdict = [line for line in checker.stdout.splitlines() if line.startswith("s ")]
        result["status"] = "UNSAT"
        result["drat"] = verdict[-1] if verdict else "NO VERDICT"
        result["verified"] = bool(verdict) and verdict[-1] in ("s VERIFIED", "s TRIVIAL UNSAT")
    else:
        result["status"] = f"ERROR {solver.returncode}"
        result["verified"] = False
        result["stderr"] = solver.stderr[-500:]
    result["seconds"] = round(time.time() - started, 3)
    if not keep:
        for path in (cnf_path, proof_path):
            if os.path.exists(path):
                os.remove(path)
    return result


def neighbourhood_graphs(delta, k):
    output = subprocess.run([GENG, "-q", f"-D{k}", str(delta)], capture_output=True, text=True, check=True)
    selected = []
    for line in output.stdout.splitlines():
        line = line.strip()
        if not line:
            continue
        size, edges = parse_graph6(line)
        degree = [0] * size
        for a, b in edges:
            degree[a] += 1
            degree[b] += 1
        if min(degree) >= 1 and max(degree) <= k:
            selected.append(line)
    return selected


def degree_sequences(delta, k):
    sequences = []
    def extend(prefix, smallest):
        if len(prefix) == delta:
            if sum(prefix) % 2 == 0:
                sequences.append(tuple(prefix))
            return
        for value in range(smallest, k + 1):
            extend(prefix + [value], value)
    extend([], 1)
    return sequences


def kill_leftover_solvers(workdir):
    marker = os.path.abspath(workdir) + os.sep
    for entry in os.listdir("/proc"):
        if not entry.isdigit():
            continue
        try:
            with open(f"/proc/{entry}/cmdline", "rb") as handle:
                arguments = handle.read().split(b"\0")
        except OSError:
            continue
        if arguments and arguments[0].decode(errors="replace") in (CADICAL, DRAT_TRIM) and any(marker in a.decode(errors="replace") for a in arguments[1:]):
            try:
                os.kill(int(entry), 9)
            except OSError:
                pass


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--n", type=int, required=True)
    parser.add_argument("--k", type=int, required=True)
    parser.add_argument("--m", type=int, required=True)
    parser.add_argument("--deltas", type=str, default="auto")
    parser.add_argument("--mode", choices=["H", "free", "degseq"], default="H")
    parser.add_argument("--workers", type=int, default=8)
    parser.add_argument("--workdir", type=str, default="work")
    parser.add_argument("--out", type=str, required=True)
    parser.add_argument("--keep", action="store_true")
    parser.add_argument("--limit", type=int, default=0)
    parser.add_argument("--stop-on-sat", action="store_true")
    parser.add_argument("--free-deltas", type=str, default="")
    parser.add_argument("--graph6", type=str, default="")
    parser.add_argument("--degseq-deltas", type=str, default="")
    args = parser.parse_args()
    os.makedirs(args.workdir, exist_ok=True)
    minimum_delta = -(-2 * args.m // args.n)
    if args.deltas == "auto":
        deltas = list(range(max(minimum_delta, 1), args.n))
    else:
        deltas = [int(token) for token in args.deltas.split(",")]
    free_deltas = {int(token) for token in args.free_deltas.split(",") if token}
    degseq_deltas = {int(token) for token in args.degseq_deltas.split(",") if token}
    cases = []
    for delta in deltas:
        if args.mode == "H" and delta not in free_deltas and delta not in degseq_deltas:
            graphs = [args.graph6] if args.graph6 else neighbourhood_graphs(delta, args.k)
            if args.limit:
                graphs = graphs[: args.limit]
            cases.extend((args.n, args.k, args.m, delta, graph6, args.workdir, args.keep) for graph6 in graphs)
        elif (args.mode == "degseq" or delta in degseq_deltas) and delta not in free_deltas:
            cases.extend((args.n, args.k, args.m, delta, "deg:" + ",".join(map(str, sequence)), args.workdir, args.keep) for sequence in degree_sequences(delta, args.k))
        else:
            cases.append((args.n, args.k, args.m, delta, None, args.workdir, args.keep))
    started = time.time()
    summary = {"SAT": 0, "UNSAT": 0, "ERROR": 0, "unverified": 0}
    per_delta = {}
    cases.sort(key=lambda case: case[4] is not None)
    with open(args.out, "w") as log, Pool(args.workers) as pool:
        log.write(json.dumps({"header": vars(args), "minimum_delta": minimum_delta, "deltas": deltas, "cases": len(cases)}) + "\n")
        for result in pool.imap_unordered(solve_case, cases, chunksize=1):
            log.write(json.dumps(result) + "\n")
            log.flush()
            status = result["status"] if result["status"] in ("SAT", "UNSAT") else "ERROR"
            summary[status] += 1
            if not result["verified"]:
                summary["unverified"] += 1
            bucket = per_delta.setdefault(result["delta"], {"cases": 0, "SAT": 0, "UNSAT": 0, "ERROR": 0, "max_seconds": 0.0, "total_seconds": 0.0})
            bucket["cases"] += 1
            bucket[status] += 1
            bucket["max_seconds"] = max(bucket["max_seconds"], result["seconds"])
            bucket["total_seconds"] = round(bucket["total_seconds"] + result["seconds"], 3)
            if status == "SAT":
                print("SAT", json.dumps(result), flush=True)
                if args.stop_on_sat:
                    pool.terminate()
                    break
        kill_leftover_solvers(args.workdir)
        final = {"summary": summary, "per_delta": per_delta, "wall_seconds": round(time.time() - started, 1), "total_cases": len(cases)}
        log.write(json.dumps(final) + "\n")
    print(json.dumps(final))


if __name__ == "__main__":
    main()
