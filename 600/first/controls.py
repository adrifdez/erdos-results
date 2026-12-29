import argparse
import itertools
import os
import random
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
CADICAL = os.environ.get("CADICAL", "cadical")
DRAT_TRIM = os.environ.get("DRAT_TRIM", "drat-trim")
OUT = HERE / "controls"
PUBLISHED = {
    1: {3: 3, 4: 3, 5: 6, 6: 6, 7: 9, 8: 12, 9: 18, 10: 18, 11: 21, 12: 27, 13: 30, 14: 36},
    2: {13: 39, 14: 44, 15: 51},
    3: {13: 45, 14: 52, 15: 60},
}
results = []


def report(ok, name, detail=""):
    line = f"{'PASS' if ok else 'FAIL'} {name} {detail}".rstrip()
    results.append(ok)
    print(line, flush=True)


def run_pipeline(n, k, min_edges, jobs, stop_on_sat=False, timeout=0):
    run = OUT / "runs" / f"n{n}_k{k}_E{min_edges}"
    env = dict(os.environ, RUN=str(run), JOBS=str(jobs))
    if stop_on_sat:
        env["STOP_ON_SAT"] = "1"
    if timeout:
        env["SOLVE_TIMEOUT"] = str(timeout)
    subprocess.run(["bash", str(HERE / "run.sh"), str(n), str(k), str(min_edges)], env=env, capture_output=True, text=True)
    summary = (run / "summary.txt").read_text().splitlines()
    witness = None
    if summary[0].startswith("WITNESS"):
        witness = run / summary[0].split(": ")[-1]
    return summary, witness


def check_graph(path, k, min_edges=None):
    command = [sys.executable, str(HERE / "check_graph.py"), str(path), str(k)]
    if min_edges is not None:
        command.append(str(min_edges))
    result = subprocess.run(command, capture_output=True, text=True)
    return result.returncode == 0, result.stdout.strip().splitlines()


def brute_values(n):
    if n <= 8:
        output = subprocess.run([str(HERE / "brute"), "labelled", str(n)], capture_output=True, text=True, check=True).stdout
    else:
        geng = subprocess.Popen(["nauty-geng", "-q", str(n)], stdout=subprocess.PIPE)
        output = subprocess.run([str(HERE / "brute"), "graph6", str(n)], stdin=geng.stdout, capture_output=True, text=True, check=True).stdout
        geng.wait()
    values = {}
    for row in output.strip().splitlines():
        fields = dict(part.split("=") for part in row.split())
        values[int(fields["k"])] = int(fields["M"])
    return values


def section_small(max_n, jobs):
    table = {}
    for n in range(3, max_n + 1):
        table[n] = brute_values(n)
    for n, values in table.items():
        for k, best in values.items():
            if k == 1 and n in PUBLISHED[1]:
                report(best == PUBLISHED[1][n], f"brute M_1({n})", f"brute={best} published={PUBLISHED[1][n]}")
    for n, values in table.items():
        for k, best in values.items():
            upper, _ = run_pipeline(n, k, best + 1, jobs)
            proved = upper[0].startswith("PROVED")
            lower, witness = run_pipeline(n, k, best, jobs, stop_on_sat=True) if best > 0 else (["WITNESS: empty"], None)
            accepted = witness is not None and check_graph(witness, k, best)[0]
            report(proved and accepted, f"sat-vs-brute M_{k}({n})={best}", f"upper:{upper[0].split(':')[0]} lower:{'witness accepted' if accepted else lower[0]}")
    return table


def local_search_witness(n, k, target, seconds, tag):
    folder = OUT / "witness"
    folder.mkdir(parents=True, exist_ok=True)
    path = folder / f"{tag}.txt"
    for seed in range(1, 6):
        try:
            result = subprocess.run([str(HERE / "lsearch"), str(n), str(k), str(target), "4000000000", str(seed)], capture_output=True, text=True, timeout=seconds)
        except subprocess.TimeoutExpired:
            continue
        if result.returncode == 0:
            path.write_text(result.stdout)
            return path
    return None


def plant(graph, k, expect, min_edges=None, perturb=None):
    command = [sys.executable, str(HERE / "plant.py"), str(graph), str(k), "--expect", expect]
    if min_edges is not None:
        command += ["--min-edges", str(min_edges)]
    if perturb is not None:
        command += ["--perturb", perturb]
    result = subprocess.run(command, capture_output=True, text=True)
    return result.returncode == 0, " ".join(result.stdout.split())


def section_published(jobs, sat_witness_up_to, include):
    witnesses = {}
    for k, row in PUBLISHED.items():
        for n, best in row.items():
            if (k == 1 and n <= 10) or (include and (k, n) not in include):
                continue
            upper, _ = run_pipeline(n, k, best + 1, jobs)
            report(upper[0].startswith("PROVED"), f"published M_{k}({n})={best}: no graph with {best + 1} edges", upper[1])
            witness = None
            if n <= sat_witness_up_to or k == 1:
                lower, witness = run_pipeline(n, k, best, jobs, stop_on_sat=True, timeout=900)
            source = "sat"
            if witness is None:
                witness = local_search_witness(n, k, best, 300, f"n{n}_k{k}_E{best}")
                source = "local search"
            accepted = witness is not None and check_graph(witness, k, best)[0]
            planted = plant(witness, k, "sat") if accepted else (False, "")
            report(accepted and planted[0], f"published M_{k}({n})={best}: witness with {best} edges", f"{source}; {planted[1]}")
            witnesses[(n, k)] = witness
    return witnesses


def toggled_graphs(path):
    tokens = Path(path).read_text().split()
    n = int(tokens[1])
    numbers = list(map(int, tokens[2:]))
    edges = {(min(u, v), max(u, v)) for u, v in zip(numbers[0::2], numbers[1::2])}
    for pair in itertools.combinations(range(n), 2):
        yield n, edges ^ {pair}, pair


def books_in_range(n, edges, k):
    matrix = [[0] * n for _ in range(n)]
    for u, v in edges:
        matrix[u][v] = matrix[v][u] = 1
    return all(1 <= sum(matrix[u][w] * matrix[v][w] for w in range(n)) <= k for u, v in edges)


def write_graph(path, n, edges):
    path.write_text(f"n {n}\n" + "".join(f"{u} {v}\n" for u, v in sorted(edges)))


def section_checker(witness_list):
    folder = OUT / "perturbed"
    folder.mkdir(parents=True, exist_ok=True)
    for path, k in witness_list:
        broken = agreed = 0
        disagreements = []
        for n, edges, pair in toggled_graphs(path):
            target = folder / "toggle.txt"
            write_graph(target, n, edges)
            valid_here = books_in_range(n, edges, k)
            valid_checker, _ = check_graph(target, k)
            broken += not valid_here
            agreed += valid_here == valid_checker
            if valid_here != valid_checker:
                disagreements.append(pair)
        total = n * (n - 1) // 2
        report(agreed == total and broken > 0, f"checker on all {total} one-edge toggles of {path.name}", f"{broken} break the property, all rejected; disagreements={disagreements[:3]}")
    path, k = witness_list[0]
    tokens = path.read_text().split()
    malformed = {
        "loop": path.read_text() + f"{tokens[2]} {tokens[2]}\n",
        "repeated edge": path.read_text() + f"{tokens[3]} {tokens[2]}\n",
        "vertex out of range": path.read_text() + f"0 {tokens[1]}\n",
    }
    for label, text in malformed.items():
        target = folder / "malformed.txt"
        target.write_text(text)
        report(not check_graph(target, k)[0], f"checker rejects {label}")
    report(not check_graph(path, k, len(tokens[2:]) // 2 + 1)[0], "checker rejects a witness one edge short of the claimed count")


def section_planted(witness, k):
    tokens = witness.read_text().split()
    count = len(tokens[2:]) // 2
    ok, text = plant(witness, k, "sat")
    report(ok, f"planted {witness.name} in its case CNF at E={count}", text)
    ok, text = plant(witness, k, "unsat", min_edges=count + 1)
    report(ok, f"planted {witness.name} at E={count + 1} is refused", text)
    for perturb in ("add", "remove"):
        ok, text = plant(witness, k, "unsat", perturb=perturb)
        if text.startswith("no "):
            print(f"NOTE planted {witness.name}: {text}")
            continue
        report(ok, f"planted {witness.name} with one edge toggled ({perturb}) is refused", text)


def drat_verdict(cnf, proof):
    result = subprocess.run([DRAT_TRIM, str(cnf), str(proof), "-w"], capture_output=True, text=True)
    lines = [line for line in result.stdout.splitlines() if line.startswith("s ")]
    return lines[-1] if lines else "none"


def section_damaged_proof():
    folder = OUT / "damaged"
    folder.mkdir(parents=True, exist_ok=True)
    cnf = folder / "case.cnf"
    subprocess.run([sys.executable, str(HERE / "encode.py"), "13", "3", "46", str(cnf), "--max-degree", "8", "--inner-edges", "10", "--top-triangles"], check=True, capture_output=True)
    proof = folder / "case.drat"
    solved = subprocess.run([CADICAL, "-q", "--binary=false", str(cnf), str(proof)], capture_output=True)
    lines = proof.read_text().splitlines()
    additions = [index for index, line in enumerate(lines) if not line.startswith("d ")]
    report(solved.returncode == 20 and drat_verdict(cnf, proof) == "s VERIFIED", "intact text proof is verified", f"{len(lines)} lines, {len(additions)} additions")
    rng = random.Random(600)
    every_third = set(additions[::3])
    variants = {
        "second half of the proof removed": lines[: len(lines) // 2],
        "last tenth of the proof removed": lines[: len(lines) * 9 // 10],
        "every third added clause removed": [line for index, line in enumerate(lines) if index not in every_third],
        "one literal negated in each of 50 random added clauses": None,
    }
    flipped = list(lines)
    for index in rng.sample(additions[:-1], min(50, len(additions) - 1)):
        literals = flipped[index].split()
        if len(literals) > 1:
            literals[0] = str(-int(literals[0]))
            flipped[index] = " ".join(literals)
    variants["one literal negated in each of 50 random added clauses"] = flipped
    for label, damaged in variants.items():
        target = folder / "damaged.drat"
        target.write_text("\n".join(damaged) + "\n")
        verdict = drat_verdict(cnf, target)
        report(verdict != "s VERIFIED", f"damaged proof rejected: {label}", verdict)
    binary = folder / "case.bin.drat"
    subprocess.run([CADICAL, "-q", str(cnf), str(binary)], capture_output=True)
    data = binary.read_bytes()
    target = folder / "damaged.bin.drat"
    target.write_bytes(data[: len(data) // 2])
    verdict = drat_verdict(cnf, target)
    report(verdict != "s VERIFIED", "damaged binary proof rejected: truncated to half", verdict)


def build_binaries():
    for name, extra in (("brute", []), ("lsearch", ["-lm"])):
        binary = HERE / name
        source = HERE / f"{name}.c"
        if not binary.exists() or binary.stat().st_mtime < source.stat().st_mtime:
            subprocess.run(["gcc", "-O2", "-o", str(binary), str(source)] + extra, check=True)


def main():
    build_binaries()
    parser = argparse.ArgumentParser()
    parser.add_argument("--jobs", type=int, default=8)
    parser.add_argument("--small-up-to", type=int, default=10)
    parser.add_argument("--sat-witness-up-to", type=int, default=12)
    parser.add_argument("--only", nargs="*", default=["small", "published", "checker", "planted", "proof"])
    parser.add_argument("--published", nargs="*", default=[], help="k,n pairs such as 3,15")
    parser.add_argument("--extra-witness", nargs="*", default=[], help="path,k pairs")
    args = parser.parse_args()
    witness_list = []
    if "small" in args.only:
        section_small(args.small_up_to, args.jobs)
    if "published" in args.only:
        include = {tuple(map(int, item.split(","))) for item in args.published}
        found = section_published(args.jobs, args.sat_witness_up_to, include)
        witness_list += [(path, k) for (n, k), path in sorted(found.items()) if path is not None]
    for item in args.extra_witness:
        path, k = item.rsplit(",", 1)
        witness_list.append((Path(path).resolve(), int(k)))
    if "checker" in args.only and witness_list:
        section_checker(witness_list)
    if "planted" in args.only:
        for path, k in witness_list:
            section_planted(path, k)
    if "proof" in args.only:
        section_damaged_proof()
    passed = sum(results)
    print(f"TOTAL PASS={passed} FAIL={len(results) - passed}")
    sys.exit(0 if passed == len(results) else 1)


if __name__ == "__main__":
    main()
