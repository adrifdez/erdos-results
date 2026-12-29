import argparse
import json
import os
import subprocess
import sys
import time
from multiprocessing import Pool

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from encode import (GraphEncoding, automorphism_breaking, automorphisms, dimacs_body,
                    maximum_triangle_rule, minimum_triangle_rule, parse_graph6)
from bound import case_bound, case_bound_strong, feasible_profiles, feasible_profiles_exact
from encode import profile_constraints

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PIN = ["taskset", "-c", "8-27", "nice", "-n", "19"]
CADICAL = "cadical"
DRAT_TRIM = os.path.join(ROOT, "tools", "drat-trim", "drat-trim")
LRAT_CHECK = os.path.join(ROOT, "tools", "drat-trim", "lrat-check")
CHECKGRAPH = os.path.join(ROOT, "bin", "checkgraph")


def degree_range(n, k, m):
    low = -(-2 * m // n)
    feasible = [d for d in range(max(low, 0), n)
                if d + (k * d) // 2 + d * (n - 1 - d) >= m]
    return feasible


def neighbourhood_graphs(d, k):
    result = subprocess.run(["nauty-geng", "-q", "-d1", f"-D{k}", str(d)], capture_output=True, text=True)
    if result.returncode != 0:
        if "impossible mine,maxe,mindeg,maxdeg" in result.stderr and not result.stdout.strip():
            return []
        raise RuntimeError(result.stderr)
    return [line for line in result.stdout.split("\n") if line.strip()]


_base_cache = {}
WHOLE = "*"


def base_formula(n, k, m, d, profiles=False):
    key = (n, k, m, d, profiles)
    if key not in _base_cache:
        encoding = GraphEncoding(n, k, m, max_degree=d, counter_at_most=COUNTER_AT_MOST[0])
        encoding.fix_center(d)
        if not profiles:
            encoding.order_outside(d)
        _base_cache[key] = (encoding, dimacs_body(encoding.formula.clauses), len(encoding.formula.clauses))
    return _base_cache[key]


def run_profiles(task):
    n, k, m, d, index, graph6, workdir, prove, aut_limit, lrat, triangle_rule, use_bound = task
    order, link_edges = parse_graph6(graph6)
    profiles = (feasible_profiles_exact if EXACT_Y[0] else feasible_profiles)(n, k, d, link_edges, m)
    summary = {"n": n, "k": k, "m": m, "d": d, "index": index, "g6": graph6, "profiles": len(profiles),
               "solve_s": 0.0, "check_s": 0.0, "proof_bytes": 0, "status": "UNSAT", "drat": "s VERIFIED",
               "mode": "profiles"}
    if not profiles:
        summary.update(status="EXCLUDED", drat=None, bound_strong=case_bound_strong(n, k, d, link_edges))
        return summary
    for number, profile in enumerate(profiles):
        record = run_case(task[:-1] + (False,), profile=profile, tag=f"_p{number}")
        summary["solve_s"] += record["solve_s"]
        summary["check_s"] += record.get("check_s", 0.0)
        summary["proof_bytes"] += record.get("proof_bytes", 0)
        if record["status"] != "UNSAT" or (prove and record.get("drat") != "s VERIFIED"):
            summary["status"] = record["status"] if record["status"] != "UNSAT" else "UNSAT_UNVERIFIED"
            summary["failed_profile"] = profile
            summary["failed_record"] = record
            summary["graph_check"] = record.get("graph_check")
            return summary
    summary["solve_s"] = round(summary["solve_s"], 3)
    summary["check_s"] = round(summary["check_s"], 3)
    if not prove:
        summary["drat"] = None
    return summary


HYBRID_MIN_EDGES = {}
COUNTER_AT_MOST = [False]
EXACT_Y = [False]


def run_auto(task):
    d, graph6 = task[3], task[5]
    order, link_edges = parse_graph6(graph6)
    threshold = HYBRID_MIN_EDGES.get(d, -(-13 * d // 10))
    if len(link_edges) >= threshold:
        record = run_case(task)
        record["mode"] = "baseline"
        return record
    return run_profiles(task)


def run_case(task, profile=None, tag=""):
    n, k, m, d, index, graph6, workdir, prove, aut_limit, lrat, triangle_rule, use_bound = task
    if use_bound and graph6 != WHOLE:
        order, link_edges = parse_graph6(graph6)
        basic = case_bound(n, k, d, link_edges)
        strong = case_bound_strong(n, k, d, link_edges) if basic >= m else None
        exact_empty = EXACT_Y[0] and basic >= m and strong >= m and not feasible_profiles_exact(n, k, d, link_edges, m)
        if basic < m or strong < m or exact_empty:
            return {"n": n, "k": k, "m": m, "d": d, "index": index, "g6": graph6, "status": "EXCLUDED",
                    "bound_basic": basic, "bound_strong": strong, "solve_s": 0.0}
    encoding, body, base_count = base_formula(n, k, m, d, profile is not None)
    if graph6 == WHOLE:
        units = []
    else:
        order, link_edges = parse_graph6(graph6)
        assert order == d
        units = encoding.neighbourhood_units(d, link_edges)
    num_vars = encoding.formula.num_vars
    aut_count = 0
    if aut_limit and graph6 != WHOLE:
        permutations = automorphisms(d, link_edges, aut_limit)
        aut_count = len(permutations)
        num_vars, extra = automorphism_breaking(encoding, d, permutations, num_vars + 1)
        units = units + extra
    if profile is not None:
        num_vars, extra = profile_constraints(encoding, d, profile, num_vars + 1)
        units = units + extra
    if triangle_rule and graph6 != WHOLE:
        rule = minimum_triangle_rule if triangle_rule == "min" else maximum_triangle_rule
        num_vars, extra = rule(encoding, d, len(link_edges), num_vars + 1)
        units = units + extra
    stem = os.path.join(workdir, f"n{n}k{k}m{m}d{d}_{index}{tag}")
    cnf_path = stem + ".cnf"
    proof_path = stem + ".drat"
    with open(cnf_path, "w") as handle:
        handle.write(f"p cnf {num_vars} {base_count + len(units)}\n")
        handle.write(body)
        handle.write(dimacs_body(units))
    record = {"n": n, "k": k, "m": m, "d": d, "index": index, "g6": graph6, "rule": triangle_rule,
              "vars": num_vars, "clauses": base_count + len(units), "aut_used": aut_count}
    start = time.time()
    if lrat:
        proof_path = stem + ".lrat"
    solver_cmd = PIN + [CADICAL, "-q"] + (["--lrat=true", "--binary=false"] if lrat else []) + [cnf_path] + ([proof_path] if prove else [])
    solved = subprocess.run(solver_cmd, capture_output=True, text=True)
    record["solve_s"] = round(time.time() - start, 3)
    record["solver_exit"] = solved.returncode
    if solved.returncode == 20:
        record["status"] = "UNSAT"
        if prove:
            record["proof_bytes"] = os.path.getsize(proof_path)
            start = time.time()
            checker = [LRAT_CHECK, cnf_path, proof_path] if lrat else [DRAT_TRIM, cnf_path, proof_path, "-t", "50000"]
            checked = subprocess.run(PIN + checker, capture_output=True, text=True)
            record["check_s"] = round(time.time() - start, 3)
            verdict = [line for line in checked.stdout.split("\n") if line.startswith("s ")]
            record["drat"] = verdict[-1] if verdict else "NO VERDICT"
            if record["drat"] != "s VERIFIED":
                record["status"] = "UNSAT_UNVERIFIED"
                record["drat_tail"] = checked.stdout[-2000:]
    elif solved.returncode == 10:
        record["status"] = "SAT"
        true_vars = set()
        for line in solved.stdout.split("\n"):
            if line.startswith("v "):
                true_vars.update(int(tok) for tok in line[2:].split() if int(tok) > 0)
        edges = sorted(pair for pair, var in encoding.edge_var.items() if var in true_vars)
        graph_path = stem + ".graph"
        with open(graph_path, "w") as handle:
            handle.write(f"{n} {len(edges)}\n")
            handle.writelines(f"{a} {b}\n" for a, b in edges)
        checked = subprocess.run([CHECKGRAPH, graph_path, str(k), str(m)], capture_output=True, text=True)
        record["graph_check"] = checked.stdout.strip().split("\n")[-1]
        record["edges"] = edges
    else:
        record["status"] = "ERROR"
        record["stderr"] = solved.stderr[-2000:]
    for path in (cnf_path, proof_path):
        if os.path.exists(path):
            os.remove(path)
    return record


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("n", type=int)
    parser.add_argument("k", type=int)
    parser.add_argument("m", type=int)
    parser.add_argument("--workers", type=int, default=6)
    parser.add_argument("--noproof", action="store_true")
    parser.add_argument("--stop-on-sat", action="store_true")
    parser.add_argument("--degrees", type=str, default="")
    parser.add_argument("--limit", type=int, default=0)
    parser.add_argument("--stride", type=int, default=1)
    parser.add_argument("--tag", type=str, default="")
    parser.add_argument("--whole", type=str, default="")
    parser.add_argument("--aut-limit", type=int, default=0)
    parser.add_argument("--lrat", action="store_true")
    parser.add_argument("--triangle-rule", choices=["", "min", "max"], default="")
    parser.add_argument("--indices", type=str, default="")
    parser.add_argument("--bound", action="store_true")
    parser.add_argument("--profiles", action="store_true")
    parser.add_argument("--hybrid", action="store_true")
    parser.add_argument("--hybrid-min-edges", type=str, default="")
    parser.add_argument("--counter-at-most", action="store_true")
    parser.add_argument("--exact-y", action="store_true")
    args = parser.parse_args()
    n, k, m = args.n, args.k, args.m
    tag = args.tag or f"n{n}_k{k}_m{m}" + ("_noproof" if args.noproof else "")
    logdir = os.path.join(ROOT, "logs")
    workdir = os.path.join(ROOT, "work", tag)
    os.makedirs(logdir, exist_ok=True)
    os.makedirs(workdir, exist_ok=True)
    progress_path = os.path.join(logdir, tag + ".jsonl")
    done = set()
    if os.path.exists(progress_path):
        with open(progress_path) as handle:
            for line in handle:
                try:
                    rec = json.loads(line)
                except json.JSONDecodeError:
                    continue
                if rec.get("status") in ("UNSAT", "SAT", "EXCLUDED"):
                    done.add((rec["d"], rec["index"]))
    for item in filter(None, args.hybrid_min_edges.split(",")):
        degree_text, edges_text = item.split(":")
        HYBRID_MIN_EDGES[int(degree_text)] = int(edges_text)
    COUNTER_AT_MOST[0] = args.counter_at_most
    EXACT_Y[0] = args.exact_y
    degrees = degree_range(n, k, m)
    if args.degrees:
        degrees = [d for d in degrees if str(d) in args.degrees.split(",")]
    tasks = []
    plan = {}
    for d in degrees:
        graphs = [WHOLE] if str(d) in args.whole.split(",") else neighbourhood_graphs(d, k)
        plan[d] = len(graphs)
        selected = list(enumerate(graphs))[::args.stride]
        if args.indices:
            wanted = {int(i) for i in args.indices.split(",")}
            selected = [item for item in selected if item[0] in wanted]
        if args.limit:
            selected = selected[:args.limit]
        for index, graph6 in selected:
            if (d, index) not in done:
                tasks.append((n, k, m, d, index, graph6, workdir, not args.noproof, args.aut_limit, args.lrat, args.triangle_rule, args.bound))
    summary_path = os.path.join(logdir, tag + ".plan")
    with open(summary_path, "w") as handle:
        json.dump({"n": n, "k": k, "m": m, "degrees": degrees, "cases_per_degree": plan,
                   "total_cases": sum(plan.values()), "already_done": len(done),
                   "to_run": len(tasks)}, handle)
        handle.write("\n")
    print(open(summary_path).read(), flush=True)
    found_sat = False
    with Pool(args.workers) as pool, open(progress_path, "a") as progress:
        worker = run_auto if args.hybrid else (run_profiles if args.profiles else run_case)
        for record in pool.imap_unordered(worker, tasks, chunksize=1):
            progress.write(json.dumps(record) + "\n")
            progress.flush()
            if record["status"] not in ("UNSAT", "EXCLUDED"):
                print(json.dumps(record), flush=True)
            if record["status"] == "SAT" and args.stop_on_sat:
                found_sat = True
                pool.terminate()
                break
    print("finished", "found_sat" if found_sat else "", flush=True)


if __name__ == "__main__":
    main()
