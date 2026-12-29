import argparse
import os
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from encode import GraphEncoding, dimacs_body

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CHECKGRAPH = os.path.join(ROOT, "bin", "checkgraph")


def solve(n, k, m, workdir, timeout):
    encoding = GraphEncoding(n, k, m)
    path = os.path.join(workdir, f"plain_n{n}_k{k}_m{m}.cnf")
    with open(path, "w") as handle:
        handle.write(f"p cnf {encoding.formula.num_vars} {len(encoding.formula.clauses)}\n")
        handle.write(dimacs_body(encoding.formula.clauses))
    start = time.time()
    try:
        result = subprocess.run(["cadical", "-q", path], capture_output=True, text=True, timeout=timeout)
        code = result.returncode
    except subprocess.TimeoutExpired:
        os.remove(path)
        return "TIMEOUT", time.time() - start, None
    os.remove(path)
    elapsed = time.time() - start
    if code == 20:
        return "UNSAT", elapsed, None
    if code != 10:
        return f"ERROR{code}", elapsed, None
    true_vars = set()
    for line in result.stdout.split("\n"):
        if line.startswith("v "):
            true_vars.update(int(tok) for tok in line[2:].split() if int(tok) > 0)
    edges = sorted(pair for pair, var in encoding.edge_var.items() if var in true_vars)
    graph_path = os.path.join(workdir, f"plain_n{n}_k{k}_m{m}.graph")
    with open(graph_path, "w") as handle:
        handle.write(f"{n} {len(edges)}\n")
        handle.writelines(f"{a} {b}\n" for a, b in edges)
    checked = subprocess.run([CHECKGRAPH, graph_path, str(k), str(m)], capture_output=True, text=True)
    return "SAT", elapsed, checked.stdout.strip().split("\n")[-1] + " " + graph_path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("n", type=int)
    parser.add_argument("k", type=int)
    parser.add_argument("m", type=int)
    parser.add_argument("--timeout", type=float, default=None)
    args = parser.parse_args()
    workdir = os.path.join(ROOT, "work", "plain")
    os.makedirs(workdir, exist_ok=True)
    status, elapsed, info = solve(args.n, args.k, args.m, workdir, args.timeout)
    print(f"plain n={args.n} k={args.k} m={args.m} status={status} time={elapsed:.2f}s {info or ''}", flush=True)


if __name__ == "__main__":
    main()
