import argparse
import itertools
import os
import random
import subprocess
import sys

import check667
import cnf667
import drive667


VALIDATION = [
    ("R(5,3)=14", 5, 1, 2, 14),
    ("R(K5-e,K3)=11", 5, 2, 2, 11),
    ("R(K6-e,K3)=17", 6, 2, 2, 17),
    ("N_{4,3}(1)=4", 4, 3, 1, 4),
    ("N_{4,3}(2)=7", 4, 3, 2, 7),
    ("N_{4,3}(3)=10", 4, 3, 3, 10),
    ("N_{4,3}(4)=13", 4, 3, 4, 13),
]

BRUTE_CASES = [
    (4, 3, 2, 6),
    (5, 3, 2, 6),
    (5, 6, 2, 6),
    (5, 7, 3, 6),
    (6, 10, 3, 6),
    (6, 5, 3, 6),
    (5, 4, 3, 6),
]


class Results:
    def __init__(self):
        self.failed = 0

    def report(self, name, ok, detail=""):
        print(f"{'PASS' if ok else 'FAIL'} {name}{': ' + detail if detail else ''}", flush=True)
        if not ok:
            self.failed += 1


def make_config(args, root):
    namespace = argparse.Namespace(
        cadical=args.cadical, drat_trim=args.drat_trim, limit=args.limit, check_limit=args.check_limit,
        max_clauses=50_000_000, max_literals=500_000_000, proof_max_mb=4000, keep_proof_mb=0, keep_proofs=False,
        symmetry="all", encoding="auto", direct_limit=args.direct_limit, max_m=10, deadline=0, root=root,
    )
    return drive667.Config(namespace)


def run_cadical(args, cnf_path, proof_path=None):
    command = [args.cadical, "-q", cnf_path] + ([proof_path] if proof_path else [])
    completed = subprocess.run(command, capture_output=True, text=True)
    text = completed.stdout
    if "s SATISFIABLE" in text:
        return "SAT", cnf667.parse_model(text)
    if "s UNSATISFIABLE" in text:
        return "UNSAT", None
    return "UNKNOWN", None


def adjacency_from_model(model, n):
    return cnf667.model_to_adjacency(model, n)


def enumerate_models(args, work, p, q, m, n, symmetry, encoding, cap):
    formula, _ = cnf667.build(p, q, m, n, symmetry, encoding, args.direct_limit)
    table = cnf667.edge_variable_table(n)
    pairs = [(i, j) for i in range(n) for j in range(i + 1, n)]
    path = os.path.join(work, f"enum_{p}_{q}_{m}_{n}_{symmetry}_{encoding}.cnf")
    found = []
    while len(found) <= cap:
        blocking = [[-table[pair] if blocked[pair] else table[pair] for pair in pairs] for blocked in found]
        cnf667.write_formula(formula, path, extra_clauses=blocking)
        status, model = run_cadical(args, path)
        if status == "UNSAT":
            os.remove(path)
            return found
        if status != "SAT":
            os.remove(path)
            return None
        found.append({pair: table[pair] in model for pair in pairs})
    os.remove(path)
    return None


def all_labeled_graphs(n):
    pairs = [(i, j) for i in range(n) for j in range(i + 1, n)]
    for code in range(1 << len(pairs)):
        neighbours = [0] * n
        for bit, (i, j) in enumerate(pairs):
            if code >> bit & 1:
                neighbours[i] |= 1 << j
                neighbours[j] |= 1 << i
        yield code, neighbours


def satisfies_definition(neighbours, p, q, m):
    return not check667.check_witness(neighbours, p, q, m)


def satisfies_symmetry_breaking(neighbours):
    n = len(neighbours)
    for i in range(n):
        for j in range(i + 1, n):
            for k in range(n):
                if k in (i, j):
                    continue
                a = neighbours[i] >> k & 1
                b = neighbours[j] >> k & 1
                if a != b:
                    if a > b:
                        return False
                    break
    return True


def code_of(neighbours, permutation, pairs):
    code = 0
    for bit, (i, j) in enumerate(pairs):
        if neighbours[permutation[i]] >> permutation[j] & 1:
            code |= 1 << bit
    return code


def brute_force_case(p, q, m, n):
    pairs = [(i, j) for i in range(n) for j in range(i + 1, n)]
    good = {}
    for code, neighbours in all_labeled_graphs(n):
        if satisfies_definition(neighbours, p, q, m):
            good[code] = neighbours
    symmetric = {code for code, neighbours in good.items() if satisfies_symmetry_breaking(neighbours)}
    seen = set()
    classes = 0
    uncovered = 0
    permutations = list(itertools.permutations(range(n)))
    for code, neighbours in good.items():
        if code in seen:
            continue
        orbit = {code_of(neighbours, permutation, pairs) for permutation in permutations}
        seen |= orbit
        classes += 1
        if not orbit & symmetric:
            uncovered += 1
    return {"labeled": len(good), "symmetric": len(symmetric), "classes": classes, "uncovered": uncovered,
            "codes": set(good), "symmetric_codes": symmetric}


def model_code(model, n):
    pairs = [(i, j) for i in range(n) for j in range(i + 1, n)]
    return sum(1 << bit for bit, pair in enumerate(pairs) if model[pair])


def control_validation(args, results, root):
    config = make_config(args, root)
    witnesses = {}
    for name, p, q, m, big_n in VALIDATION:
        below = drive667.solve(config, p, q, m, big_n - 1)
        at = drive667.solve(config, p, q, m, big_n)
        ok = below["status"] == "SAT" and below.get("witness_ok") and at["status"] == "UNSAT" and at.get("proof_verified")
        lower_ok = True
        if big_n - 2 >= 1:
            lower = drive667.solve(config, p, q, m, big_n - 2)
            lower_ok = lower["status"] == "SAT"
        detail = f"n={big_n - 1} {below['status']}, n={big_n} {at['status']} verified={at.get('proof_verified')}"
        results.report(f"validation {name}", bool(ok and lower_ok), detail)
        if below.get("graph6"):
            witnesses[(p, q, m)] = below["graph6"]
    return witnesses


def find_clique_flip(neighbours, m):
    n = len(neighbours)
    for subset in itertools.combinations(range(n), m + 1):
        missing = [(a, b) for a, b in itertools.combinations(subset, 2) if not neighbours[a] >> b & 1]
        if len(missing) == 1:
            return missing[0]
    return None


def find_density_flip(neighbours, p, q):
    n = len(neighbours)
    for subset in itertools.combinations(range(n), p):
        present = [(a, b) for a, b in itertools.combinations(subset, 2) if neighbours[a] >> b & 1]
        if len(present) == q and present:
            return present[0]
    return None


def flipped(neighbours, pair):
    a, b = pair
    copy = list(neighbours)
    copy[a] ^= 1 << b
    copy[b] ^= 1 << a
    return copy


def to_graph6_bits(neighbours):
    n = len(neighbours)
    return cnf667.to_graph6([[bool(neighbours[i] >> j & 1) for j in range(n)] for i in range(n)])


def checker_verdict(p, q, m, graph6):
    completed = subprocess.run([sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), "check667.py"),
                                "witness", str(p), str(q), str(m), graph6], capture_output=True, text=True)
    return completed.returncode, completed.stdout.strip()


def control_flips(results, witnesses):
    tested = {"clique": 0, "density": 0}
    for (p, q, m), graph6 in sorted(witnesses.items()):
        neighbours = check667.parse_graph6(graph6)
        code, verdict = checker_verdict(p, q, m, graph6)
        results.report(f"intact witness p={p} q={q} m={m} accepted", code == 0 and verdict.startswith("ACCEPT"), verdict)
        pair = find_clique_flip(neighbours, m)
        if pair:
            tested["clique"] += 1
            code, verdict = checker_verdict(p, q, m, to_graph6_bits(flipped(neighbours, pair)))
            results.report(f"flip {pair} creating K{m + 1} in p={p} q={q} m={m} witness rejected",
                           code != 0 and "clique" in verdict and "sparse" not in verdict, verdict)
        pair = find_density_flip(neighbours, p, q) if len(neighbours) >= p else None
        if pair:
            tested["density"] += 1
            code, verdict = checker_verdict(p, q, m, to_graph6_bits(flipped(neighbours, pair)))
            results.report(f"flip {pair} breaking density in p={p} q={q} m={m} witness rejected",
                           code != 0 and "sparse" in verdict and "clique" not in verdict, verdict)
    return tested


def table_witnesses(path, per_p):
    if not path or not os.path.exists(path):
        return {}
    rows = check667.read_table(path)
    chosen = {}
    for p in sorted({row["p"] for row in rows}):
        ranked = sorted((row for row in rows if row["p"] == p), key=lambda row: (-row["N"], row["q"]))
        for row in ranked[:per_p]:
            chosen[(row["p"], row["q"], row["m"])] = row["graph6"]
    return chosen


def read_cnf_clauses(path):
    clauses = []
    with open(path) as handle:
        for line in handle:
            if line.startswith(("p", "c")) or not line.strip():
                continue
            clauses.append([int(token) for token in line.split()[:-1]])
    return clauses


def ascii_lemmas(lines):
    return [[int(token) for token in line.split()[:-1]] for line in lines if line.strip() and not line.startswith("d")]


def binary_lemmas(data):
    lemmas = []
    position = 0
    while position < len(data):
        kind = data[position]
        position += 1
        clause = []
        complete = False
        while position < len(data):
            value = 0
            shift = 0
            while position < len(data):
                byte = data[position]
                position += 1
                value |= (byte & 127) << shift
                shift += 7
                if not byte & 128:
                    break
            else:
                break
            if value == 0:
                complete = True
                break
            clause.append((value >> 1) * (-1 if value & 1 else 1))
        if complete and kind == ord("a"):
            lemmas.append(clause)
    return lemmas


def unit_propagation_conflict(clauses):
    assignment = {}
    changed = True
    while changed:
        changed = False
        for clause in clauses:
            open_literals = []
            satisfied = False
            for literal in clause:
                value = assignment.get(abs(literal))
                if value is None:
                    open_literals.append(literal)
                elif value == (literal > 0):
                    satisfied = True
                    break
            if satisfied:
                continue
            if not open_literals:
                return True
            if len(open_literals) == 1:
                assignment[abs(open_literals[0])] = open_literals[0] > 0
                changed = True
    return False


def drat_verdict(args, cnf_path, proof_path):
    completed = subprocess.run([args.drat_trim, cnf_path, proof_path, "-t", str(args.check_limit)], capture_output=True, text=True)
    lines = [line.strip() for line in completed.stdout.splitlines()]
    verified = completed.returncode == 0 and "s VERIFIED" in lines and "s NOT VERIFIED" not in lines
    return verified, "c ERROR: no conflict" in lines


def unrefuting_cut(formula, lemma_lists):
    size = len(lemma_lists) // 2
    while size > 0 and unit_propagation_conflict(formula + [lemma for lemmas in lemma_lists[:size] for lemma in lemmas]):
        size //= 2
    return size


def control_proofs(args, results, work):
    cnf_path = os.path.join(work, "r53.cnf")
    binary_path = os.path.join(work, "r53.drat")
    ascii_path = os.path.join(work, "r53.txt")
    bad_path = os.path.join(work, "r53_bad")
    cnf667.write_cnf(cnf_path, 5, 1, 2, 14, "all", "auto", args.direct_limit)
    formula = read_cnf_clauses(cnf_path)
    binary_status = subprocess.run([args.cadical, "-q", cnf_path, binary_path], capture_output=True, text=True).stdout
    ascii_status = subprocess.run([args.cadical, "-q", "--no-binary", cnf_path, ascii_path], capture_output=True, text=True).stdout
    results.report("R(5,3) n=14 solved UNSAT with binary and text proofs",
                   "s UNSATISFIABLE" in binary_status and "s UNSATISFIABLE" in ascii_status)
    results.report("full binary proof verified", drat_verdict(args, cnf_path, binary_path)[0])
    results.report("full text proof verified", drat_verdict(args, cnf_path, ascii_path)[0])
    results.report("formula alone has no unit-propagation conflict", not unit_propagation_conflict(formula))
    with open(binary_path, "rb") as handle:
        data = handle.read()
    with open(ascii_path) as handle:
        lines = handle.readlines()
    cases = []
    byte_cut = len(data) // 2
    while byte_cut > 0 and unit_propagation_conflict(formula + binary_lemmas(data[:byte_cut])):
        byte_cut //= 2
    cases.append((f"binary proof cut to {byte_cut} of {len(data)} bytes", data[:byte_cut], binary_lemmas(data[:byte_cut])))
    line_cut = unrefuting_cut(formula, [ascii_lemmas([line]) for line in lines])
    cases.append((f"text proof cut to {line_cut} of {len(lines)} lines", "".join(lines[:line_cut]).encode(), ascii_lemmas(lines[:line_cut])))
    cases.append(("empty proof", b"", []))
    for label, content, lemmas in cases:
        expected_rejection = not unit_propagation_conflict(formula + lemmas)
        with open(bad_path, "wb") as handle:
            handle.write(content)
        verified, no_conflict = drat_verdict(args, cnf_path, bad_path)
        results.report(f"{label} rejected for lack of a conflict", expected_rejection and not verified and no_conflict,
                       f"cut lemmas give no propagation conflict: {expected_rejection}")
        os.remove(bad_path)
    satisfiable_path = os.path.join(work, "r53_13.cnf")
    cnf667.write_cnf(satisfiable_path, 5, 1, 2, 13, "all", "auto", args.direct_limit)
    results.report("n=14 proof rejected against the satisfiable n=13 CNF", not drat_verdict(args, satisfiable_path, binary_path)[0])
    for path in (cnf_path, binary_path, ascii_path, satisfiable_path):
        os.remove(path)


def control_units(args, results, work, witnesses):
    n = 6
    bipartite = [[(i < 3) != (j < 3) for j in range(n)] for i in range(n)]
    models = enumerate_models(args, work, 4, 3, 2, n, "all", "auto", 50)
    unique = models is not None and len(models) == 1 and all(models[0][(i, j)] == bipartite[i][j] for i in range(n) for j in range(i + 1, n))
    results.report("p=4 q=3 m=2 n=6 with symmetry breaking has exactly one model, K33 on {0,1,2}|{3,4,5}", unique,
                   f"models={None if models is None else len(models)}")
    models = enumerate_models(args, work, 4, 3, 2, n, "none", "auto", 50)
    results.report("p=4 q=3 m=2 n=6 without symmetry breaking has exactly 10 labeled models", models is not None and len(models) == 10,
                   f"models={None if models is None else len(models)}")
    table = cnf667.edge_variable_table(n)
    cnf_path = os.path.join(work, "unit.cnf")
    proof_path = os.path.join(work, "unit.drat")
    formula, _ = cnf667.build(4, 3, 2, n, "all", "auto", args.direct_limit)
    cnf667.write_formula(formula, cnf_path, [table[(0, 1)]])
    completed = subprocess.run([args.cadical, "-q", cnf_path, proof_path], capture_output=True, text=True)
    unsat = "s UNSATISFIABLE" in completed.stdout
    results.report("unit x01 (violated by the unique model) with symmetry breaking is UNSAT, proof verified",
                   unsat and drat_verdict(args, cnf_path, proof_path)[0])
    formula, _ = cnf667.build(4, 3, 2, n, "none", "auto", args.direct_limit)
    cnf667.write_formula(formula, cnf_path, [table[(0, 1)]])
    status, model = run_cadical(args, cnf_path)
    ok = status == "SAT" and table[(0, 1)] in model
    if ok:
        graph6 = cnf667.to_graph6(cnf667.model_to_adjacency(model, n))
        code, verdict = checker_verdict(4, 3, 2, graph6)
        ok = code == 0
    results.report("unit x01 without symmetry breaking is SAT, model has edge 01 and passes the checker", ok)
    graph6 = witnesses.get((5, 1, 2))
    if graph6:
        adjacency = cnf667.from_graph6(graph6)
        size = len(adjacency)
        table = cnf667.edge_variable_table(size)
        edge = next((i, j) for i in range(size) for j in range(i + 1, size) if adjacency[i][j])
        formula, _ = cnf667.build(5, 1, 2, size, "none", "auto", args.direct_limit)
        cnf667.write_formula(formula, cnf_path, [-table[edge]])
        status, model = run_cadical(args, cnf_path)
        ok = status == "SAT" and table[edge] not in model
        if ok:
            code, verdict = checker_verdict(5, 1, 2, cnf667.to_graph6(cnf667.model_to_adjacency(model, size)))
            ok = code == 0
        results.report(f"R(5,3) n=13 witness with unit removing its edge {edge}, no symmetry breaking: SAT and checker accepts", ok)
    for path in (cnf_path, proof_path):
        if os.path.exists(path):
            os.remove(path)


def control_brute(args, results, work):
    for p, q, m, n in BRUTE_CASES:
        truth = brute_force_case(p, q, m, n)
        results.report(f"symmetry breaking keeps a member of every class p={p} q={q} m={m} n={n}",
                       truth["uncovered"] == 0 and truth["classes"] > 0,
                       f"classes={truth['classes']} labeled={truth['labeled']} symmetric={truth['symmetric']}")
        for encoding in ("direct", "seqtrue", "seqfalse"):
            for symmetry, expected in (("none", truth["codes"]), ("all", truth["symmetric_codes"])):
                if len(expected) > args.enum_cap:
                    continue
                models = enumerate_models(args, work, p, q, m, n, symmetry, encoding, args.enum_cap)
                got = None if models is None else {model_code(model, n) for model in models}
                results.report(f"models equal definition p={p} q={q} m={m} n={n} {encoding} {symmetry}", got == expected,
                               f"expected={len(expected)} got={None if got is None else len(got)}")


def control_random_fixed(args, results, work, seed=667):
    generator = random.Random(seed)
    trials = [(5, 3, 3, 12), (5, 6, 4, 12), (6, 7, 3, 12), (6, 10, 4, 10), (7, 11, 3, 12), (7, 15, 4, 12), (7, 6, 2, 12)]
    for p, q, m, n in trials:
        construction = check667.construction_graph(p, q, m)
        base = construction if construction is not None and len(construction) >= n else None
        agree = 0
        positives = 0
        total = 0
        for trial in range(12):
            if base is not None and trial % 2 == 0:
                permutation = list(range(n))
                generator.shuffle(permutation)
                neighbours = [0] * n
                for a, b in itertools.combinations(range(n), 2):
                    if base[a] >> b & 1:
                        neighbours[permutation[a]] |= 1 << permutation[b]
                        neighbours[permutation[b]] |= 1 << permutation[a]
                for _ in range(generator.choice((0, 0, 1, 2))):
                    a, b = generator.sample(range(n), 2)
                    neighbours = flipped(neighbours, (a, b))
            else:
                density = generator.choice((0.5, 0.7, 0.85))
                neighbours = [0] * n
                for a, b in itertools.combinations(range(n), 2):
                    if generator.random() < density:
                        neighbours[a] |= 1 << b
                        neighbours[b] |= 1 << a
            expected = satisfies_definition(neighbours, p, q, m)
            adjacency = [[bool(neighbours[i] >> j & 1) for j in range(n)] for i in range(n)]
            pairs = [(i, j) for i in range(n) for j in range(i + 1, n)]
            for encoding in ("direct", "seqtrue", "seqfalse"):
                if encoding == "direct" and cnf667.per_set_clause_count(p, q, "direct") > 5000:
                    continue
                formula, _ = cnf667.build(p, q, m, n, "none", encoding, args.direct_limit)
                path = os.path.join(work, "fixed.cnf")
                cnf667.write_formula(formula, path, cnf667.edge_units(adjacency, pairs))
                status, _ = run_cadical(args, path)
                os.remove(path)
                total += 1
                positives += expected
                agree += (status == "SAT") == expected and status in ("SAT", "UNSAT")
        results.report(f"fixed graphs agree with definition p={p} q={q} m={m} n={n}", agree == total and 0 < positives < total,
                       f"{agree}/{total} agree, {positives} satisfy the definition")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", default="controls")
    parser.add_argument("--only", default="validation,flips,proofs,units,brute,fixed")
    parser.add_argument("--limit", type=int, default=1800)
    parser.add_argument("--check-limit", type=int, default=3600)
    parser.add_argument("--direct-limit", type=int, default=300)
    parser.add_argument("--enum-cap", type=int, default=400)
    parser.add_argument("--table", default="out/table.txt")
    parser.add_argument("--cadical", default=os.environ.get("CADICAL", "cadical"))
    parser.add_argument("--drat-trim", default=os.environ.get("DRAT_TRIM", "drat-trim"))
    args = parser.parse_args()
    root = os.path.abspath(args.root)
    work = os.path.join(root, "scratch")
    os.makedirs(work, exist_ok=True)
    selected = set(args.only.split(","))
    results = Results()
    witnesses = {}
    if "validation" in selected or "flips" in selected or "units" in selected:
        witnesses = control_validation(args, results, root)
    if "flips" in selected:
        first = control_flips(results, witnesses)
        second = control_flips(results, table_witnesses(args.table, 3))
        for kind in ("clique", "density"):
            count = first[kind] + second[kind]
            results.report(f"{kind} flips tested on at least 3 witnesses", count >= 3, f"{count} tested")
    if "proofs" in selected:
        control_proofs(args, results, work)
    if "units" in selected:
        control_units(args, results, work, witnesses)
    if "brute" in selected:
        control_brute(args, results, work)
    if "fixed" in selected:
        control_random_fixed(args, results, work)
    print(f"controls failed: {results.failed}")
    return 1 if results.failed else 0


if __name__ == "__main__":
    sys.exit(main())
