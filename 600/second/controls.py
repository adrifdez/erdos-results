import json
import os
import random
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
CONTROL_DIR = os.path.join(HERE, "controls")
CADICAL = os.environ.get("CADICAL", "cadical")
DRAT_TRIM = os.environ.get("DRAT_TRIM", "drat-trim")
WORKERS = os.environ.get("WORKERS", "8")

PUBLISHED = {
    (1, 3): 3, (1, 4): 3, (1, 5): 6, (1, 6): 6, (1, 7): 9, (1, 8): 12, (1, 9): 18,
    (1, 10): 18, (1, 11): 21, (1, 12): 27, (1, 13): 30, (1, 14): 36,
    (2, 13): 39, (2, 14): 44, (2, 15): 51, (2, 16): 57,
    (3, 13): 45, (3, 14): 52, (3, 15): 60,
}

failures = []


def report(name, ok, detail=""):
    print(f"{'PASS' if ok else 'FAIL'} {name} {detail}".rstrip(), flush=True)
    if not ok:
        failures.append(name)


def brute_tables(n):
    path = os.path.join(CONTROL_DIR, f"brute-geng-{n}.txt")
    if not os.path.exists(path):
        geng = subprocess.Popen(["nauty-geng", "-q", str(n)], stdout=subprocess.PIPE)
        output = subprocess.run([os.path.join(HERE, "brute"), "graph6", str(n)], stdin=geng.stdout, capture_output=True, text=True, check=True).stdout
        geng.wait()
        with open(path, "w") as handle:
            handle.write(output)
    with open(path) as handle:
        lines = handle.read().split("\n")
    values = {}
    sequences = {}
    for line in lines:
        parts = line.split()
        if not parts:
            continue
        if parts[0] == "M":
            values[int(parts[2])] = int(parts[3])
        else:
            sequences[parts[2]] = int(parts[3])
    return values, sequences


def labelled_values(n):
    output = subprocess.run([os.path.join(HERE, "brute"), "labelled", str(n)], capture_output=True, text=True, check=True).stdout
    return {int(p[2]): int(p[3]) for p in (line.split() for line in output.splitlines()) if p and p[0] == "M"}


def pipeline(n, k, e, tag="", extra_env=None):
    env = dict(os.environ, WORKERS=WORKERS, RUN_TAG=tag)
    env.update(extra_env or {})
    subprocess.run(["bash", os.path.join(HERE, "run.sh"), str(n), str(k), str(e)], env=env, capture_output=True, text=True)
    run_dir = os.path.join(HERE, "runs", f"n{n}-k{k}-E{e}" + (f"-{tag}" if tag else ""))
    with open(os.path.join(run_dir, "summary.txt")) as handle:
        summary = handle.read()
    results = {}
    results_dir = os.path.join(run_dir, "results")
    for name in os.listdir(results_dir):
        if name.endswith(".json"):
            with open(os.path.join(results_dir, name)) as handle:
                record = json.loads(handle.read())
            results[record["case"]] = record
    return summary, results, run_dir


def result_value(summary):
    line = [l for l in summary.splitlines() if l.startswith("RESULT")][-1]
    if " = " in line:
        return int(line.split(" = ")[1].split(":")[0])
    if " <= " in line:
        return ("below", int(line.split(" <= ")[1].split(":")[0]))
    return line


def control_brute_agreement():
    for n in (7, 8):
        geng_values, _ = brute_tables(n)
        report(f"brute-labelled-equals-geng-n{n}", labelled_values(n) == geng_values, str(sorted(geng_values.items())))
    observed = {n: (labelled_values(n) if n <= 8 else brute_tables(n)[0])[1] for n in range(3, 11)}
    expected = {n: PUBLISHED[(1, n)] for n in range(3, 11)}
    report("brute-M1-equals-published-n3..10", observed == expected, str(observed))


def control_pipeline_versus_brute():
    for n in range(4, 11):
        values, sequences = brute_tables(n)
        top_k = n - 2 if n <= 9 else 4
        for k in range(1, top_k + 1):
            summary, results, _ = pipeline(n, k, 1)
            value = result_value(summary)
            realized = {s for s, book in sequences.items() if book <= k}
            satisfiable = {c for c, r in results.items() if r["status"] == "SAT" and r["verified"]}
            all_verified = all(r["verified"] for r in results.values())
            same = value == values[k] and realized == satisfiable and all_verified
            report(f"pipeline-equals-brute-n{n}-k{k}", same, f"M={value} brute={values[k]} sat-sequences={len(satisfiable)} realized={len(realized)} cases={len(results)}")


def damaged_witness_checks(witness_path, k, edges_claimed, label):
    with open(witness_path) as handle:
        tokens = handle.read().split()
    n = int(tokens[0])
    edges = [(int(tokens[2 + 2 * i]), int(tokens[3 + 2 * i])) for i in range(int(tokens[1]))]
    scratch = os.path.join(CONTROL_DIR, f"damaged-{label}.txt")

    def check(edge_list, claimed=None):
        with open(scratch, "w") as handle:
            handle.write(f"{n} {len(edge_list)}\n" + "".join(f"{u} {v}\n" for u, v in edge_list))
        command = [sys.executable, os.path.join(HERE, "checker.py"), scratch, str(k)]
        if claimed is not None:
            command.append(str(claimed))
        return subprocess.run(command, capture_output=True, text=True).returncode == 0

    report(f"checker-accepts-{label}", check(edges, edges_claimed))
    present = set(edges)
    additions = [(u, v) for u in range(n) for v in range(u + 1, n) if (u, v) not in present and (v, u) not in present]
    accepted_additions = sum(check(edges + [pair]) for pair in additions)
    report(f"checker-rejects-every-added-edge-{label}", accepted_additions == 0, f"{len(additions)} additions, {accepted_additions} accepted")
    accepted_removals = sum(check([e for e in edges if e != removed], edges_claimed) for removed in edges)
    report(f"checker-rejects-every-removed-edge-at-claimed-count-{label}", accepted_removals == 0, f"{len(edges)} removals, {accepted_removals} accepted")
    if k == 1:
        accepted_bare = sum(check([e for e in edges if e != removed]) for removed in edges)
        report(f"checker-rejects-every-removed-edge-by-book-sizes-{label}", accepted_bare == 0, f"{accepted_bare} accepted")
    u, v = edges[0]
    report(f"checker-rejects-loop-{label}", not check(edges[:-1] + [(u, u)]))
    report(f"checker-rejects-repeated-edge-{label}", not check(edges[:-1] + [(v, u)]))


def control_published():
    witnesses = {}
    for (k, n), value in sorted(PUBLISHED.items(), key=lambda item: (item[0][1], item[0][0])):
        if (k, n) == (2, 16) and os.environ.get("WITH_M2_16") != "1":
            continue
        summary, results, run_dir = pipeline(n, k, value)
        reported = result_value(summary)
        above = [r for r in results.values() if r["edges"] > value]
        refuted = all(r["status"] == "UNSAT" and r["verified"] for r in above)
        at_value = [c for c, r in results.items() if r["edges"] == value and r["status"] == "SAT" and r["verified"]]
        report(f"published-M{k}({n})={value}", reported == value and refuted and bool(at_value), f"pipeline says {reported}; {len(above)} cases with more edges all UNSAT+DRAT={refuted}; witnesses at value {len(at_value)}")
        if at_value:
            witness_path = os.path.join(run_dir, "results", f"{sorted(at_value)[0]}.witness")
            checked = subprocess.run([sys.executable, os.path.join(HERE, "checker.py"), witness_path, str(k), str(value)], capture_output=True, text=True)
            report(f"witness-M{k}({n})-independent-check", checked.returncode == 0, checked.stdout.strip())
            witnesses[(k, n)] = witness_path
    return witnesses


def control_witness_damage(witnesses):
    for (k, n) in ((3, 15), (2, 15), (1, 14)):
        if (k, n) in witnesses:
            damaged_witness_checks(witnesses[(k, n)], k, PUBLISHED[(k, n)], f"M{k}({n})")


def drat_verified(cnf, proof):
    output = subprocess.run([DRAT_TRIM, cnf, proof, "-t", "20000"], capture_output=True, text=True).stdout
    return "s VERIFIED" in output.splitlines()


def control_damaged_proofs():
    sys.path.insert(0, HERE)
    from encode import build, parse_case

    directory = os.path.join(CONTROL_DIR, "proofs")
    os.makedirs(directory, exist_ok=True)
    cases = ["9-9-9-9-9-9-8-8-8-8-8-7-7-6-6", "10-10-10-9-9-9-8-8-8-8-8-7-7-7-7-5"]
    paths = []
    for name in cases:
        degrees = parse_case(name)
        n = len(degrees)
        cnf = os.path.join(directory, f"{name}.cnf")
        proof = os.path.join(directory, f"{name}.drat")
        with open(cnf, "w") as handle:
            handle.write(build(n, 3, degrees).dimacs())
        status = subprocess.run([CADICAL, "-q", "--no-binary", cnf, proof], capture_output=True).returncode
        paths.append((cnf, proof))
        report(f"proof-intact-verifies-{name}", status == 20 and drat_verified(cnf, proof))
    cnf, proof = paths[0]
    with open(proof) as handle:
        lines = handle.readlines()
    additions = [i for i, line in enumerate(lines) if not line.startswith("d ")]
    last_quarter = set(additions[3 * len(additions) // 4 :])
    random_fifth = set(random.Random(600).sample(additions, len(additions) // 5))
    variants = {
        "first-half-only": lines[: len(lines) // 2],
        "last-quarter-of-lemmas-removed": [line for i, line in enumerate(lines) if i not in last_quarter],
        "random-fifth-of-lemmas-removed": [line for i, line in enumerate(lines) if i not in random_fifth],
    }
    for label, kept in variants.items():
        damaged = os.path.join(directory, f"damaged-{label}.drat")
        with open(damaged, "w") as handle:
            handle.writelines(kept)
        report(f"proof-damaged-rejected-{label}", not drat_verified(cnf, damaged), f"{len(lines)} -> {len(kept)} lines")
    other_cnf, other_proof = paths[1]
    report("proof-of-other-case-rejected", not drat_verified(cnf, other_proof))
    for name in os.listdir(directory):
        os.remove(os.path.join(directory, name))


def control_mutants():
    for mutant in ("no-lower-bound", "book-plus-one"):
        for n in (7, 8):
            values, _ = brute_tables(n)
            mismatches = []
            for k in range(1, n - 2):
                summary, _, _ = pipeline(n, k, 1, tag=f"mutant-{mutant}", extra_env={"MUTANT": mutant})
                if result_value(summary) != values[k]:
                    mismatches.append(k)
            report(f"mutant-{mutant}-detected-n{n}", bool(mismatches), f"mismatching k: {mismatches}")


def control_sequences():
    for args in (("13", "3", "46"), ("14", "2", "45"), ("15", "3", "61"), ("12", "1", "28")):
        fast = subprocess.run([sys.executable, os.path.join(HERE, "seqgen.py"), *args], capture_output=True, text=True).stdout.split()
        naive = subprocess.run([sys.executable, os.path.join(HERE, "seqcheck.py"), *args], capture_output=True, text=True).stdout.split()
        report(f"seqgen-equals-naive-{'-'.join(args)}", sorted(fast) == sorted(naive), f"{len(fast)} sequences")
    naive_path = os.path.join(HERE, "seqcheck", "n16-k3-E65.naive")
    if os.path.exists(naive_path):
        fast = subprocess.run([sys.executable, os.path.join(HERE, "seqgen.py"), "16", "3", "65"], capture_output=True, text=True).stdout.split()
        with open(naive_path) as handle:
            naive = handle.read().split()
        report("seqgen-equals-naive-16-3-65", sorted(fast) == sorted(naive), f"{len(fast)} sequences")


def main():
    os.makedirs(CONTROL_DIR, exist_ok=True)
    selected = sys.argv[1:] or ["brute", "sequences", "pipeline", "published", "proofs", "mutants"]
    if "brute" in selected:
        control_brute_agreement()
    if "sequences" in selected:
        control_sequences()
    if "pipeline" in selected:
        control_pipeline_versus_brute()
    if "published" in selected:
        control_witness_damage(control_published())
    if "proofs" in selected:
        control_damaged_proofs()
    if "mutants" in selected:
        control_mutants()
    print(f"SUMMARY {'ALL PASS' if not failures else 'FAILURES: ' + ' '.join(failures)}")
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
