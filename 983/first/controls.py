import argparse
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import check983


def read_lines(path):
    with open(path) as handle:
        return handle.read().splitlines()


def write_claim(path, n, r, M, witness, cuts):
    lines = [f"n {n}", f"r {r}", f"M {M}", "witness " + " ".join(map(str, witness)), f"cuts {len(cuts)}"]
    lines += ["cut " + " ".join(map(str, cut)) if cut else "cut" for cut in cuts]
    with open(path, "w") as handle:
        handle.write("\n".join(lines) + "\n")


def run_checker(claim_path, workdir, extra=()):
    command = [sys.executable, "-I", os.path.join(HERE, "check983.py"), "--workdir", workdir, *extra, claim_path]
    result = subprocess.run(command, capture_output=True, text=True)
    line = (result.stdout.strip().splitlines() or ["(no output)"])[-1]
    fields = line.split()
    if fields and fields[0] == "PASS":
        return "PASS", line
    if len(fields) >= 3 and fields[0] == "FAIL":
        return fields[2], line
    return "UNPARSED", line + result.stderr[-300:]


def find_violating_swap(n, r, witness):
    inside = set(witness)
    for added in range(1, n + 1):
        if added in inside:
            continue
        for removed in reversed(witness):
            candidate = [a for a in witness if a != removed] + [added]
            try:
                check983.check_witness(n, r, len(candidate), candidate)
            except check983.Rejected as rejection:
                if rejection.code == "witness-violated":
                    return removed, added, candidate
    raise RuntimeError("no violating swap found")


def first_composite_outside(cut):
    for c in range(4, 1000):
        if not check983.is_prime(c) and c not in cut:
            return c
    raise RuntimeError("unreachable")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("claim")
    parser.add_argument("--workdir", required=True)
    args = parser.parse_args()
    os.makedirs(args.workdir, exist_ok=True)
    claim = check983.parse_claim(args.claim)
    n, r, M, witness, cuts = claim["n"], claim["r"], claim["M"], claim["witness"], claim["cuts"]
    variants = []

    def variant(name, expected, M_value, witness_value, cuts_value, extra=()):
        path = os.path.join(args.workdir, f"control_{name}.txt")
        write_claim(path, n, r, M_value, witness_value, cuts_value)
        variants.append((name, expected, path, list(extra)))

    variant("intact", "PASS", M, witness, cuts)
    outside = next(a for a in range(1, n + 1) if a not in set(witness))
    variant("witness_one_extra_same_M", "witness-size", M, witness + [outside], cuts)
    variant("witness_one_extra_claimed_M_plus_1", "witness-violated", M + 1, witness + [outside], cuts)
    removed, added, swapped = find_violating_swap(n, r, witness)
    variant(f"witness_swap_{removed}_for_{added}", "witness-violated", M, swapped, cuts)
    variant("claimed_M_minus_1", "cnf-satisfiable", M - 1, witness[:-1], cuts)
    bad = [list(c) for c in cuts]
    bad[0][0] = first_composite_outside(bad[0])
    variant("cut_with_composite", "cut-invalid", M, witness, bad)
    larger = [list(c) for c in cuts]
    larger[0].append(next(p for p in range(2, n + 1) if check983.is_prime(p) and p not in larger[0]))
    variant("cut_with_r_plus_1_primes", "cut-invalid", M, witness, larger)
    beyond = [list(c) for c in cuts]
    beyond[0][-1] = next(p for p in range(n + 1, 10 * n + 10) if check983.is_prime(p))
    variant("cut_with_prime_above_n", "cut-invalid", M, witness, beyond)
    shorter = [list(c) for c in cuts]
    shorter[0] = shorter[0][:-1]
    variant("cut_with_r_minus_1_primes", "cut-invalid", M, witness, shorter)

    failures = 0
    for name, expected, path, extra in variants:
        got, line = run_checker(path, args.workdir, extra)
        ok = got == expected
        failures += not ok
        print(f"{'OK ' if ok else 'BAD'} {name}: expected {expected}, got {got} | {line[:200]}", flush=True)

    outcomes = {}
    for index in range(len(cuts)):
        reduced = cuts[:index] + cuts[index + 1 :]
        path = os.path.join(args.workdir, f"control_drop_cut_{index}.txt")
        write_claim(path, n, r, M, witness, reduced)
        got, line = run_checker(path, args.workdir)
        outcomes.setdefault(got, []).append(index)
        os.remove(path)
    needed = outcomes.get("cnf-satisfiable", [])
    ok = bool(needed) and set(outcomes) <= {"cnf-satisfiable", "PASS"}
    failures += not ok
    summary = ", ".join(f"{code}: {len(indices)}" for code, indices in sorted(outcomes.items()))
    print(f"{'OK ' if ok else 'BAD'} needed_cut_removed: dropped each of {len(cuts)} cuts in turn -> {summary}; "
          f"needed cuts (CNF becomes satisfiable): {[cuts[i] for i in needed][:6]}{' ...' if len(needed) > 6 else ''}",
          flush=True)

    proof_dir = os.path.join(args.workdir, "proof")
    os.makedirs(proof_dir, exist_ok=True)
    got, line = run_checker(args.claim, proof_dir, ["--keep"])
    stem = os.path.join(proof_dir, f"n{n:03d}_r{r:02d}")
    proof = stem + ".drat"
    empty_clause_only = os.path.join(args.workdir, "empty_clause_only.drat")
    with open(empty_clause_only, "w") as target:
        target.write("0\n")
    got_full, line_full = run_checker(args.claim, args.workdir, ["--proof", proof])
    got_empty, line_empty = run_checker(args.claim, args.workdir, ["--proof", empty_clause_only])
    for name, expected, got_value, text in (
        ("kept_proof_rechecked", "PASS", got_full, line_full),
        ("proof_with_only_the_empty_clause", "proof-rejected", got_empty, line_empty),
    ):
        ok = got_value == expected
        failures += not ok
        print(f"{'OK ' if ok else 'BAD'} {name}: expected {expected}, got {got_value} | {text[:200]}", flush=True)
    shutil.rmtree(proof_dir)
    print("ALL CONTROLS BEHAVED AS EXPECTED" if failures == 0 else f"{failures} CONTROLS MISBEHAVED", flush=True)
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
