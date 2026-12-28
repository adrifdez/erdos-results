import os
import shutil
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check983

CADICAL = "cadical"
DRAT_TRIM = os.environ.get("DRAT_TRIM", "drat-trim")
HERE = os.path.dirname(os.path.abspath(__file__))
WORK = os.path.join(HERE, "work_planted")


def write_claim(path, n, r, M, witness, cuts):
    with open(path, "w") as handle:
        handle.write(f"n {n}\nr {r}\nM {M}\nwitness {' '.join(map(str, witness))}\ncuts {len(cuts)}\n")
        for cut in cuts:
            handle.write("cut " + " ".join(map(str, cut)) + "\n")


def verdict(path, proof=None):
    try:
        report = check983.verify(path, WORK, CADICAL, DRAT_TRIM, proof=proof, keep=False, timeout=550)
        return "PASS " + report.get("refutation", "")
    except check983.Rejected as rejection:
        return f"FAIL {rejection.code}"


def run(command):
    return subprocess.run(command, capture_output=True, text=True)


def drat_verdict(cnf_path, proof_path):
    result = run([DRAT_TRIM, cnf_path, proof_path, "-t", "550"])
    return [line.strip() for line in result.stdout.splitlines() if line.startswith("s ")]


def next_prime_outside(cut, n):
    for p in range(2, n + 1):
        if check983.is_prime(p) and p not in cut:
            return p
    return None


def main():
    claim_path = sys.argv[1]
    os.makedirs(WORK, exist_ok=True)
    claim = check983.parse_claim(claim_path)
    n, r, M, witness, cuts = claim["n"], claim["r"], claim["M"], claim["witness"], claim["cuts"]
    tag = os.path.basename(claim_path)
    stem = os.path.join(WORK, tag.replace(".txt", ""))
    print(f"== {tag}: n={n} r={r} M={M} cuts={len(cuts)}", flush=True)
    print("intact:", verdict(claim_path), flush=True)
    write_claim(stem + "_lower.txt", n, r, M - 1, witness[:-1], cuts)
    print("M-1 claimed with witness minus its last element:", verdict(stem + "_lower.txt"), flush=True)
    extra = next(x for x in range(1, n + 1) if x not in witness)
    write_claim(stem + "_plus.txt", n, r, M + 1, sorted(witness + [extra]), cuts)
    print(f"M+1 claimed with witness + {extra}:", verdict(stem + "_plus.txt"), flush=True)
    damaged = {}
    for index, cut in enumerate(cuts):
        replacement = next_prime_outside(cut, n)
        if replacement is None:
            continue
        changed = list(cuts)
        changed[index] = sorted(cut[1:] + [replacement]) if cut else cut
        write_claim(stem + "_cut.txt", n, r, M, witness, changed)
        result = verdict(stem + "_cut.txt")
        damaged.setdefault(result.split(" (")[0], []).append(index)
    print("each cut with its smallest prime replaced by the least prime outside it:", {k: len(v) for k, v in damaged.items()}, flush=True)
    cnf = check983.build_cnf(n, r, M + 1, cuts)
    cnf_path = stem + "_intact.cnf"
    proof_path = stem + "_intact.drat"
    cnf.write(cnf_path)
    status = run([CADICAL, "-q", "--binary=false", cnf_path, proof_path]).returncode
    core_path = stem + "_core.cnf"
    print("intact CNF:", status, drat_verdict(cnf_path, proof_path), flush=True)
    run([DRAT_TRIM, cnf_path, proof_path, "-c", core_path, "-t", "550"])
    core = set()
    with open(core_path) as handle:
        for line in handle:
            if line.startswith("p") or not line.strip():
                continue
            core.add(tuple(sorted(int(v) for v in line.split()[:-1])))
    support = {m: check983.prime_factors(m) for m in range(1, n + 1)}
    dominance = [c for c in cnf.clauses if len(c) == 2 and c[0] < 0 < c[1] and -c[0] <= n and c[1] <= n and support[-c[0]] < support[c[1]]]
    used = [c for c in dominance if tuple(sorted(c)) in core]
    print(f"dominance clauses: {len(dominance)}, in the DRAT core: {len(used)}", flush=True)
    if used:
        dropped = check983.Cnf(cnf.num_vars)
        target = used[len(used) // 2]
        dropped.clauses = [c for c in cnf.clauses if c != target]
        dropped_path = stem + "_drop1.cnf"
        dropped.write(dropped_path)
        print(f"one core dominance clause {target} dropped, original proof:", drat_verdict(dropped_path, proof_path), flush=True)
    none = check983.Cnf(cnf.num_vars)
    dominance_set = {tuple(c) for c in dominance}
    none.clauses = [c for c in cnf.clauses if tuple(c) not in dominance_set]
    none_path = stem + "_nodom.cnf"
    none.write(none_path)
    result = run([CADICAL, "-q", none_path])
    print("all dominance clauses dropped, CaDiCaL exit:", result.returncode, flush=True)
    if result.returncode == 10:
        model = {int(t) for line in result.stdout.splitlines() if line.startswith("v ") for t in line.split()[1:]}
        chosen = [m for m in range(1, n + 1) if m in model]
        line = f"x {n} {r} {len(chosen)} {len(chosen)} " + " ".join(map(str, chosen)) + "\n"
        check = subprocess.run(["./witness_brute"], input=line, capture_output=True, text=True)
        print("  its model:", len(chosen), "elements;", check.stdout.strip(), flush=True)
    with open(proof_path) as handle:
        lines = handle.readlines()
    half = stem + "_half.drat"
    with open(half, "w") as handle:
        handle.writelines(lines[: len(lines) // 2])
    print("proof truncated to half:", drat_verdict(cnf_path, half), flush=True)
    empty = stem + "_empty.drat"
    with open(empty, "w") as handle:
        handle.write("0\n")
    print("proof that only claims the empty clause:", drat_verdict(cnf_path, empty), flush=True)
    flipped = stem + "_flip.drat"
    additions = [i for i, line in enumerate(lines) if not line.startswith("d") and len(line.split()) > 2]
    victim = additions[len(additions) // 3] if additions else None
    if victim is not None:
        parts = lines[victim].split()
        parts[0] = str(-int(parts[0]))
        mutated = list(lines)
        mutated[victim] = " ".join(parts) + "\n"
        with open(flipped, "w") as handle:
            handle.writelines(mutated)
        print(f"proof with the first literal of lemma line {victim} negated:", drat_verdict(cnf_path, flipped), flush=True)
    print("checker with the saved text proof:", verdict(claim_path, proof=proof_path), flush=True)
    print("checker with the truncated proof:", verdict(claim_path, proof=half), flush=True)
    original = check983.build_cnf

    def reversed_dominance(n_, r_, target_, cuts_, symmetry=True):
        built = original(n_, r_, target_, cuts_, symmetry)
        built.clauses = [[-c[1], -c[0]] if tuple(c) in dominance_set else c for c in built.clauses]
        return built

    check983.build_cnf = reversed_dominance
    print("PLANTED unsound encoding (dominance reversed), intact claim:", verdict(claim_path), flush=True)
    print("PLANTED unsound encoding (dominance reversed), M-1 claim:", verdict(stem + "_lower.txt"), flush=True)
    check983.build_cnf = original
    shutil.rmtree(WORK, ignore_errors=True)


if __name__ == "__main__":
    main()
