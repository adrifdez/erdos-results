#!/usr/bin/env python3
import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction
from itertools import combinations

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from check_witness import check_covering, check_record, decimal12, is_prime

results = []


def report(name, ok, detail=""):
    results.append({"control": name, "ok": bool(ok), "detail": detail})
    print(f"{'PASS' if ok else 'FAIL'}  {name}" + (f"  ({detail})" if detail else ""), flush=True)


def primes_upto(n):
    return [p for p in range(2, n + 1) if is_prime(p)]


def run_json(command):
    output = subprocess.run(command, capture_output=True, text=True)
    if output.returncode != 0:
        raise RuntimeError(f"{command} exited with {output.returncode}: {output.stderr}")
    lines = [line for line in output.stdout.splitlines() if line.startswith("{")]
    return json.loads(lines[-1])


def class_masks(n, p):
    masks = [0] * p
    for m in range(1, n + 1):
        masks[m % p] |= 1 << (m - 1)
    return masks


def brute_force_covers(n, subset, masks):
    full = (1 << n) - 1
    reachable = {0}
    for p in subset:
        reachable = {r | c for r in reachable for c in masks[p]}
    return full in reachable


def brute_force_all_subsets(n):
    primes = primes_upto(n)
    masks = {p: class_masks(n, p) for p in primes}
    full = (1 << n) - 1
    decisions = {}

    def walk(index, chosen, reachable):
        if index == len(primes):
            decisions[tuple(chosen)] = full in reachable
            return
        walk(index + 1, chosen, reachable)
        p = primes[index]
        walk(index + 1, chosen + [p], {r | c for r in reachable for c in masks[p]})

    walk(0, [], {0})
    return decisions


def brute_force_mu(n, decisions):
    best = None
    for subset, covers in decisions.items():
        if covers:
            total = sum((Fraction(1, p) for p in subset), Fraction(0))
            if best is None or total < best[0]:
                best = (total, subset)
    return best


def published_table():
    table = {}
    with open(os.path.join(HERE, "published", "moreno_mu_table.json")) as handle:
        for row in json.load(handle):
            n = row["N"]
            entry = {"source": "Moreno Ruiz e7upng (mu_table.json)"}
            if row["mu"] == "infinite":
                entry["mu"] = None
            else:
                entry["mu"] = Fraction(row["mu"])
                entry["decimal"] = row["dec"]
                entry["P"] = sorted(row["P"])
            table[n] = entry
    with open(os.path.join(HERE, "published", "martini_exact_65_100.json")) as handle:
        for row in json.load(handle):
            n = row["N"]
            omitted = set(row["omit"])
            table[n] = {
                "source": "Martini y2tkaf (data/exact_65_100.json)",
                "mu": Fraction(int(row["num"]), int(row["den"])),
                "decimal": row["decimal"],
                "P": sorted(p for p in primes_upto(n) if p not in omitted),
                "maximal_sets": row["checked"],
            }
    backlands = {}
    with open(os.path.join(HERE, "published", "backlands_mu_table_3_78.json")) as handle:
        for row in json.load(handle):
            backlands[row["N"]] = row
    return table, backlands


def record_mu(record):
    if record["status"] == "infinite":
        return None
    return Fraction(int(record["mu_num"]), int(record["mu_den"]))


def ensure_records(binary, start, stop, path, threads, chain=False, seeds=()):
    if os.path.exists(path):
        os.remove(path)
    command = [sys.executable, os.path.join(HERE, "run.py"), "--from", str(start), "--to", str(stop),
               "--records", path, "--threads", str(threads), "--binary", binary, "--quiet"]
    for seed in seeds:
        command += ["--seed", seed]
    if chain:
        command.append("--chain")
    started = time.time()
    subprocess.run(command, check=True)
    records = {}
    with open(path) as handle:
        for line in handle:
            if line.strip():
                record = json.loads(line)
                records[record["N"]] = record
    return records, time.time() - started


def control_published(records, table, backlands):
    for n in range(2, 101):
        record = records[n]
        mine = record_mu(record)
        if n not in table:
            continue
        expected = table[n]
        if expected["mu"] is None:
            report(f"published N={n}", mine is None, f"{expected['source']}: no covering")
            continue
        ok = mine == expected["mu"]
        detail = f"mine {record.get('mu_decimal')}, published {expected['decimal']}"
        if ok:
            ok = abs(Fraction(record["mu_decimal"]) - Fraction(expected["decimal"])) <= Fraction(1, 10**12)
        if ok and "P" in expected:
            ok = sorted(record["P"]) == expected["P"]
            detail += ", same optimal set" if ok else f", optimal set differs: mine {record['P']} published {expected['P']}"
        if ok and "maximal_sets" in expected:
            ok = record["maximal_sets_final_pass"] == expected["maximal_sets"]
            detail += f", maximal sets {record['maximal_sets_final_pass']} vs {expected['maximal_sets']}"
        report(f"published N={n}", ok, detail + f"; {expected['source']}")
    agree = 0
    disagree = []
    for n, row in sorted(backlands.items()):
        if n not in records:
            continue
        mine = record_mu(records[n])
        theirs = None if row["mu"] == "infinite" else Fraction(row["mu"])
        same = mine == theirs and (theirs is None or sorted(row["P"]) == sorted(records[n]["P"]))
        if same and "maximal_sets" in row:
            same = row["maximal_sets"] == records[n]["maximal_sets_final_pass"]
        if same:
            agree += 1
        else:
            disagree.append(n)
    report("backlands420 table 3..78 (mu, optimal set, number of maximal sets)", not disagree,
           f"{agree} agree" + (f", differ at {disagree}" if disagree else ""))


def control_brute_force(records, binary, bf_max):
    for n in range(2, bf_max + 1):
        started = time.time()
        decisions = brute_force_all_subsets(n)
        best = brute_force_mu(n, decisions)
        elapsed = time.time() - started
        mine = record_mu(records[n])
        if best is None:
            report(f"brute force N={n}: mu", mine is None, f"no covering; {len(decisions)} subsets, {elapsed:.1f} s")
        else:
            ok = mine == best[0] and sorted(records[n]["P"]) == sorted(best[1])
            report(f"brute force N={n}: mu", ok, f"{decimal12(best[0])} with {list(best[1])}; {len(decisions)} subsets, {elapsed:.1f} s")
        for engine in ("fast", "plain", "reference"):
            output = subprocess.run([binary, "coverall", str(n), "--engine", engine], capture_output=True, text=True, check=True)
            program = {}
            for line in output.stdout.splitlines():
                subset_text, flag = line.split()
                subset = () if subset_text == "-" else tuple(int(x) for x in subset_text.split(","))
                program[subset] = flag == "1"
            mismatches = [s for s in decisions if program.get(s) != decisions[s]]
            report(f"brute force N={n}: {engine} engine, covering decision for all {len(decisions)} sets of primes",
                   not mismatches and len(program) == len(decisions),
                   f"{sum(decisions.values())} cover" + (f", mismatches {mismatches[:5]}" if mismatches else ""))


def unique_witness_point(n, residues, index):
    p, a = residues[index]
    for m in range(1, n + 1):
        if m % p == a and not any(m % q == b for j, (q, b) in enumerate(residues) if j != index):
            return m
    return None


def control_must_fail(records, binary, threads, scratch):
    for n in (30, 64, 83, 100):
        record = records[n]
        residues = [tuple(x) for x in record["residues"]]
        problems, _ = check_covering(n, residues)
        report(f"must pass: checker accepts the witness for N={n}", not problems, "; ".join(problems))
        index = next(i for i in range(len(residues)) if unique_witness_point(n, residues, i) is not None)
        p, a = residues[index]
        lonely = unique_witness_point(n, residues, index)
        changed = list(residues)
        changed[index] = (p, (a + 1) % p)
        bad = dict(record)
        bad["residues"] = [list(x) for x in changed]
        path = os.path.join(scratch, f"bad_residue_{n}.json")
        with open(path, "w") as handle:
            json.dump([bad], handle)
        exit_code = subprocess.run([sys.executable, os.path.join(HERE, "check_witness.py"), path], capture_output=True).returncode
        problems, _ = check_covering(n, changed)
        report(f"must fail: N={n}, residue of {p} changed from {a} to {(a + 1) % p}", exit_code == 1 and any("not covered" in x for x in problems),
               f"n = {lonely} left uncovered; checker exit code {exit_code}")
        removed = [x for i, x in enumerate(residues) if i != index]
        bad = dict(record)
        bad["residues"] = [list(x) for x in removed]
        bad["P"] = [q for q, _ in removed]
        bad.pop("omitted", None)
        bad.pop("mu_num", None)
        bad.pop("mu_den", None)
        bad.pop("mu_decimal", None)
        path = os.path.join(scratch, f"bad_prime_{n}.json")
        with open(path, "w") as handle:
            json.dump([bad], handle)
        exit_code = subprocess.run([sys.executable, os.path.join(HERE, "check_witness.py"), path], capture_output=True).returncode
        report(f"must fail: N={n}, prime {p} removed from the witness", exit_code == 1, f"checker exit code {exit_code}")
        mu = record_mu(record)
        below = mu - Fraction(1, 10**15)
        result = run_json([binary, "bound", str(n), f"{below.numerator}/{below.denominator}", "--threads", str(threads)])
        report(f"must fail: N={n}, bound U = mu - 1e-15, nothing with sum <= U covers", result["covering_found"] is False,
               f"{result['maximal_sets']} maximal sets checked")
        result = run_json([binary, "bound", str(n), f"{mu.numerator}/{mu.denominator}", "--strict", "--threads", str(threads)])
        report(f"must fail: N={n}, bound sum < mu, nothing covers", result["covering_found"] is False,
               f"{result['maximal_sets']} maximal sets checked")
        result = run_json([binary, "bound", str(n), f"{mu.numerator}/{mu.denominator}", "--threads", str(threads)])
        ok = result["covering_found"] is True and sorted(result["least_covering"]["P"]) == sorted(record["P"])
        report(f"must pass: N={n}, bound U = mu, a covering is found and it is the optimal set", ok,
               f"{result['maximal_sets']} maximal sets checked")
    n = 100
    record = records[n]
    failures = []
    for p in record["P"]:
        rest = [q for q in record["P"] if q != p]
        result = run_json([binary, "cover", str(n), ",".join(map(str, rest))])
        if result["covers"]:
            failures.append(p)
    report(f"must fail: N={n}, the optimal set minus any one of its {len(record['P'])} primes does not cover", not failures,
           f"covering without {failures}" if failures else "")


def control_sat(records, binary, sat_min, sat_max, scratch, threads):
    solver = shutil.which("cadical")
    if solver is None:
        report("SAT cross-check", False, "cadical not found")
        return
    jobs = []
    for n in range(sat_min, sat_max + 1):
        record = records[n]
        mu = record_mu(record)
        if mu is None:
            continue
        output = subprocess.run([binary, "list", str(n), f"{mu.numerator}/{mu.denominator}", "--strict"],
                                capture_output=True, text=True, check=True)
        sets = [[int(x) for x in line.split(",")] for line in output.stdout.split() if line]
        for subset in sets:
            jobs.append((n, tuple(subset), False))
        jobs.append((n, tuple(record["P"]), True))
    started = time.time()
    with ThreadPoolExecutor(max_workers=max(1, threads)) as pool:
        verdicts = list(pool.map(lambda job: sat_decide(solver, job[0], job[1], scratch), jobs))
    for n in range(sat_min, sat_max + 1):
        mine = [(job, verdict) for job, verdict in zip(jobs, verdicts) if job[0] == n]
        if not mine:
            continue
        below = [job for job, verdict in mine if not job[2]]
        wrong = [job[1] for job, verdict in mine if verdict != job[2]]
        report(f"SAT cross-check N={n}: all {len(below)} maximal sets below mu are UNSAT, the optimal set is SAT", not wrong,
               f"cadical" + (f", disagreements {wrong[:3]}" if wrong else ""))
    report("SAT cross-check finished", True, f"{len(jobs)} instances, {time.time() - started:.1f} s with {threads} workers")


def control_crosscheck(binary, threads, records, table):
    plans = []
    for n in (40, 60, 80, 100):
        mu = table[n]["mu"]
        plans.append((n, f"{mu.numerator}/{mu.denominator}", 1, "published mu"))
    plans.append((100, "13/10", 1, "13/10"))
    plans.append((113, "5/4", 1000, "5/4"))
    plans.append((126, "5/4", 200, "5/4"))
    for n, bound, every, label in plans:
        output = subprocess.run([binary, "crosscheck", str(n), bound, "--threads", str(threads), "--every", str(every)],
                                capture_output=True, text=True)
        lines = [line for line in output.stdout.splitlines() if line.startswith("{")]
        if output.returncode not in (0, 3) or not lines:
            report(f"engines agree N={n}, maximal sets with sum <= {label}", False, f"exit {output.returncode}: {output.stderr.strip()}")
            continue
        result = json.loads(lines[-1])
        ok = result["disagreements"] == 0 and output.returncode == 0
        sample = "every set" if every == 1 else f"every {every}th set"
        report(f"engines agree N={n}, maximal sets with sum <= {label} ({sample})", ok,
               f"{result['sets_compared']} of {result['maximal_sets']} sets, {result['covering']} cover, "
               f"cpu fast {result['cpu_s']['fast']} s, plain {result['cpu_s']['plain']} s, reference {result['cpu_s']['reference']} s"
               + (f", disagreements {result['disagreement_examples']}" if result["disagreements"] else ""))


def control_walks(binary, threads):
    for n, walks in ((60, 20), (80, 20), (100, 20), (113, 8), (126, 8)):
        output = subprocess.run([binary, "walk", str(n), str(walks), "2026", "--threads", str(threads)], capture_output=True, text=True)
        lines = [line for line in output.stdout.splitlines() if line.startswith("{")]
        if output.returncode not in (0, 3) or not lines:
            report(f"engines agree on boundary walks N={n}", False, f"exit {output.returncode}: {output.stderr.strip()}")
            continue
        result = json.loads(lines[-1])
        ok = result["disagreements"] == 0 and output.returncode == 0 and result["covering"] > 0 and result["not_covering"] > 0
        report(f"engines agree on boundary walks N={n}", ok,
               f"{walks} walks, {result['decisions']} decisions, {result['covering']} cover, {result['not_covering']} do not"
               + (f", disagreements {result['disagreement_examples']}" if result["disagreements"] else ""))


def sat_decide(solver, n, subset, scratch):
    variables = {}
    clauses = []
    for p in subset:
        row = []
        for a in range(p):
            variables[(p, a)] = len(variables) + 1
            row.append(variables[(p, a)])
        clauses.append(row)
        for i, j in combinations(row, 2):
            clauses.append([-i, -j])
    for m in range(1, n + 1):
        clauses.append([variables[(p, m % p)] for p in subset])
    handle_fd, path = tempfile.mkstemp(suffix=".cnf", dir=scratch)
    os.close(handle_fd)
    with open(path, "w") as handle:
        handle.write(f"p cnf {len(variables)} {len(clauses)}\n")
        for clause in clauses:
            handle.write(" ".join(map(str, clause)) + " 0\n")
    code = subprocess.run([solver, "-q", path], capture_output=True).returncode
    os.remove(path)
    if code not in (10, 20):
        raise RuntimeError(f"cadical returned {code}")
    return code == 10


def main():
    parser = argparse.ArgumentParser(description="Controls for program 1 (mu1200).")
    parser.add_argument("--binary", default=os.path.join(HERE, "mu1200"))
    parser.add_argument("--threads", type=int, default=int(os.environ.get("THREADS", "8")))
    parser.add_argument("--out", default=os.path.join(HERE, "controls_out"))
    parser.add_argument("--bf-max", type=int, default=28)
    parser.add_argument("--sat-min", type=int, default=21)
    parser.add_argument("--sat-max", type=int, default=36)
    parser.add_argument("--skip-crosscheck", action="store_true")
    args = parser.parse_args()
    os.makedirs(args.out, exist_ok=True)
    binary = os.path.abspath(args.binary)
    scratch = tempfile.mkdtemp(prefix="controls1200_", dir=args.out)
    started = time.time()

    independent_path = os.path.join(args.out, "records_2_100.jsonl")
    records, elapsed = ensure_records(binary, 2, 100, independent_path, args.threads)
    report("main program N=2..100, independent mode, records written", len(records) >= 99, f"{elapsed:.1f} s, {independent_path}")
    checks = [check_record(records[n])[0] for n in range(2, 101)]
    report("check_witness accepts every record N=2..100", not any(checks), "")

    chain_path = os.path.join(args.out, "records_2_100_chain.jsonl")
    chain_records, elapsed = ensure_records(binary, 2, 100, chain_path, args.threads, chain=True)
    differ = [n for n in range(2, 101) if record_mu(chain_records[n]) != record_mu(records[n])]
    report("chain mode N=2..100 gives the same mu as independent mode", not differ, f"{elapsed:.1f} s" + (f", differ at {differ}" if differ else ""))

    table, backlands = published_table()
    control_published(records, table, backlands)
    control_brute_force(records, binary, args.bf_max)
    control_must_fail(records, binary, args.threads, scratch)
    if args.sat_max >= args.sat_min:
        control_sat(records, binary, args.sat_min, args.sat_max, scratch, args.threads)
    if not args.skip_crosscheck:
        control_crosscheck(binary, args.threads, records, table)
        control_walks(binary, args.threads)

    shutil.rmtree(scratch, ignore_errors=True)
    failed = [r for r in results if not r["ok"]]
    summary = {"controls": len(results), "failed": len(failed), "seconds": round(time.time() - started, 1), "results": results}
    with open(os.path.join(args.out, "controls_summary.json"), "w") as handle:
        json.dump(summary, handle, indent=1)
    print(f"{len(results)} controls, {len(failed)} failed, {summary['seconds']} s")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
