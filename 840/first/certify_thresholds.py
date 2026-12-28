import argparse
import concurrent.futures
import gzip
import hashlib
import os
import pathlib
import shutil
import subprocess
import sys
import time

import check_witness
import cnf840

CADICAL = os.environ.get("CADICAL", "cadical")
DRAT_TRIM = os.environ.get("DRAT_TRIM", "drat-trim")


def load_column(out_directory, k):
    report = check_witness.Report()
    rows = check_witness.parse_out_file(pathlib.Path(out_directory) / f"k{k}.txt", k, report)
    column = check_witness.build_column(k, rows, report)
    if report.failures or column is None:
        sys.exit(f"cannot read column {k}")
    return column


def threshold_cases(k, column):
    cases = []
    for value, n in sorted(check_witness.thresholds_of(column).items()):
        if n - 1 < k:
            continue
        cases.append((n, column[n - 1], value))
    return cases


def run_solver(formula_path, proof_path, limit):
    command = [CADICAL, "-q", "-t", str(limit), str(formula_path)]
    if proof_path is not None:
        command.append(str(proof_path))
    start = time.monotonic()
    result = subprocess.run(command, capture_output=True, text=True)
    elapsed = time.monotonic() - start
    status = "UNKNOWN"
    for line in result.stdout.splitlines():
        if line.startswith("s "):
            status = line.split()[1]
    return status, elapsed, result.stdout


def run_checker(formula_path, proof_path, limit):
    start = time.monotonic()
    result = subprocess.run([DRAT_TRIM, str(formula_path), str(proof_path), "-t", str(limit), "-w"],
                            capture_output=True, text=True)
    elapsed = time.monotonic() - start
    verified = any(line.strip() == "s VERIFIED" for line in result.stdout.splitlines())
    return ("VERIFIED" if verified else "NOT-VERIFIED"), elapsed


def file_digest(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        for block in iter(lambda: handle.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def archive(path, destination):
    destination.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "rb") as source, gzip.open(destination, "wb", compresslevel=6) as target:
        shutil.copyfileobj(source, target)


def certify_formula(job):
    stem = job["stem"]
    work_directory = pathlib.Path(job["work_directory"])
    formula_path = work_directory / f"{stem}.cnf"
    proof_path = work_directory / f"{stem}.drat"
    if job["diameter"] is None:
        formula, _ = cnf840.build(job["k"], job["box"], job["target"], True)
        header = f"exists A in [0,{job['box'] - 1}], 0 in A, |A|={job['k']}, |A+A|>={job['target']}"
    else:
        formula, _ = cnf840.build_diameter(job["k"], job["diameter"], job["target"], job["second"],
                                           job["penultimate"])
        header = (f"exists A, min 0, max {job['diameter']}, |A|={job['k']}, |A+A|>={job['target']}, "
                  f"second={job['second']} penultimate={job['penultimate']}")
    formula.write(formula_path, [header])
    status, solve_seconds, _ = run_solver(formula_path, proof_path, job["limit"])
    proof_bytes = proof_path.stat().st_size if proof_path.exists() else 0
    check_status, check_seconds = "-", 0.0
    if status == "UNSATISFIABLE":
        check_status, check_seconds = run_checker(formula_path, proof_path, job["check_limit"])
    formula_digest = file_digest(formula_path)
    proof_digest = file_digest(proof_path) if check_status == "VERIFIED" else "-"
    if job["archive_directory"] and check_status == "VERIFIED":
        archive_root = pathlib.Path(job["archive_directory"])
        archive(formula_path, archive_root / f"{stem}.cnf.gz")
        archive(proof_path, archive_root / f"{stem}.drat.gz")
    formula_path.unlink(missing_ok=True)
    proof_path.unlink(missing_ok=True)
    return {**job, "status": status, "solve_seconds": solve_seconds, "proof_bytes": proof_bytes,
            "check": check_status, "check_seconds": check_seconds,
            "formula_sha256": formula_digest, "proof_sha256": proof_digest,
            "variables": formula.variable_count, "clauses": len(formula.clauses)}


def jobs_for_case(k, threshold, previous, split, settings):
    box = threshold - 1
    target = previous + 1
    base = {"k": k, "threshold": threshold, "box": box, "target": target, **settings}
    if split == "whole":
        return [{**base, "stem": f"k{k}_n{box}_v{target}", "diameter": None, "second": None, "penultimate": None}]
    jobs = []
    for diameter in range(k - 1, box):
        if 2 * diameter + 1 < target:
            continue
        for second, penultimate in cnf840.cubes_for_diameter(k, diameter, split):
            stem = f"k{k}_n{box}_v{target}_D{diameter}_s{second}_p{penultimate}"
            jobs.append({**base, "stem": stem, "diameter": diameter, "second": second, "penultimate": penultimate})
    return jobs


def expected_difficulty(job):
    if job["diameter"] is None:
        return 0
    return -(job["diameter"] * 1000 - (job["second"] or 0) * 10)


def companion_sat(k, threshold, value, work_directory, limit):
    stem = f"k{k}_n{threshold}_v{value}_sat"
    formula_path = pathlib.Path(work_directory) / f"{stem}.cnf"
    formula, _ = cnf840.build(k, threshold, value, True)
    formula.write(formula_path, [f"exists A in [0,{threshold - 1}], 0 in A, |A|={k}, |A+A|>={value}"])
    status, elapsed, output = run_solver(formula_path, None, limit)
    formula_path.unlink(missing_ok=True)
    if status != "SATISFIABLE":
        return status, elapsed, "no witness"
    chosen = cnf840.chosen_set(output, threshold)
    good = (len(chosen) == k and chosen[0] == 0 and chosen[-1] <= threshold - 1
            and check_witness.sumset_size(chosen) >= value)
    return status, elapsed, f"{','.join(map(str, chosen))} {'accepted' if good else 'REJECTED'}"


def summarize(case_jobs):
    if not case_jobs:
        return {"formulas": 0, "verified": 0, "unknown": 0, "verdict": "TRIVIAL", "solve_total": 0.0,
                "solve_max": 0.0, "check_total": 0.0, "proof_bytes": 0}
    statuses = [r["status"] for r in case_jobs]
    verified = sum(1 for r in case_jobs if r["check"] == "VERIFIED")
    unknown = statuses.count("UNKNOWN")
    satisfiable = statuses.count("SATISFIABLE")
    not_verified = sum(1 for r in case_jobs if r["status"] == "UNSATISFIABLE" and r["check"] != "VERIFIED")
    if satisfiable:
        verdict = "CONTRADICTION"
    elif not_verified:
        verdict = "PROOF-REJECTED"
    elif unknown:
        verdict = "NOT-CERTIFIED"
    else:
        verdict = "CERTIFIED"
    return {
        "formulas": len(case_jobs), "verified": verified, "unknown": unknown, "verdict": verdict,
        "solve_total": sum(r["solve_seconds"] for r in case_jobs),
        "solve_max": max(r["solve_seconds"] for r in case_jobs),
        "check_total": sum(r["check_seconds"] for r in case_jobs),
        "proof_bytes": sum(r["proof_bytes"] for r in case_jobs),
    }


def finished_thresholds(path):
    finished = {}
    if not os.path.exists(path):
        return finished
    with open(path) as handle:
        for line in handle:
            fields = line.split()
            if len(fields) == 13 and fields[0].isdigit() and fields[-1] in ("CERTIFIED", "TRIVIAL"):
                finished[int(fields[1])] = line.rstrip("\n")
    return finished


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("out_directory")
    parser.add_argument("k", type=int)
    parser.add_argument("work_directory")
    parser.add_argument("--split", choices=["whole", "second", "pair"], default="second")
    parser.add_argument("--limit", type=int, default=600)
    parser.add_argument("--check-limit", type=int, default=3600)
    parser.add_argument("--jobs", type=int, default=8)
    parser.add_argument("--min-threshold", type=int, default=0)
    parser.add_argument("--max-threshold", type=int, default=10 ** 6)
    parser.add_argument("--archive", default="")
    parser.add_argument("--detail", default="")
    parser.add_argument("--sat-companions", action="store_true")
    parser.add_argument("--summary", default="")
    arguments = parser.parse_args()
    work_directory = pathlib.Path(arguments.work_directory)
    work_directory.mkdir(parents=True, exist_ok=True)
    column = load_column(arguments.out_directory, arguments.k)
    finished = finished_thresholds(arguments.summary) if arguments.summary else {}
    cases = [c for c in threshold_cases(arguments.k, column)
             if arguments.min_threshold <= c[0] <= arguments.max_threshold]
    settings = {"work_directory": str(work_directory), "limit": arguments.limit,
                "check_limit": arguments.check_limit, "archive_directory": arguments.archive}
    failures = 0
    detail = open(arguments.detail, "a") if arguments.detail else None
    header = "k T box target split formulas verified unknown solve_total_s solve_max_s check_total_s proof_bytes verdict"
    summary = open(arguments.summary, "a") if arguments.summary else None
    if summary and not finished:
        summary.write(header + "\n")
    print(header, flush=True)
    with concurrent.futures.ProcessPoolExecutor(max_workers=arguments.jobs) as pool:
        pending_cases = [c for c in cases if c[0] not in finished]
        jobs = [job for threshold, previous, value in pending_cases
                for job in jobs_for_case(arguments.k, threshold, previous, arguments.split, settings)]
        jobs.sort(key=lambda job: (-job["threshold"], expected_difficulty(job)))
        expected_jobs = {threshold: 0 for threshold, previous, value in pending_cases}
        for job in jobs:
            expected_jobs[job["threshold"]] += 1
        results_by_threshold = {threshold: [] for threshold, previous, value in pending_cases}
        lines = dict(finished)

        def close_threshold(threshold, previous):
            s = summarize(results_by_threshold[threshold])
            line = (f"{arguments.k} {threshold} {threshold - 1} {previous + 1} {arguments.split} {s['formulas']} "
                    f"{s['verified']} {s['unknown']} {s['solve_total']:.1f} {s['solve_max']:.1f} "
                    f"{s['check_total']:.1f} {s['proof_bytes']} {s['verdict']}")
            lines[threshold] = line
            if summary:
                summary.write(line + "\n")
                summary.flush()

        previous_of = {threshold: previous for threshold, previous, value in pending_cases}
        for threshold in [t for t in expected_jobs if expected_jobs[t] == 0]:
            close_threshold(threshold, previous_of[threshold])
        for r in pool.map(certify_formula, jobs):
            results_by_threshold[r["threshold"]].append(r)
            if detail:
                detail.write(f"{r['stem']} {r['variables']} {r['clauses']} {r['status']} {r['solve_seconds']:.2f} "
                             f"{r['proof_bytes']} {r['check']} {r['check_seconds']:.2f} "
                             f"{r['formula_sha256']} {r['proof_sha256']}\n")
                detail.flush()
            if len(results_by_threshold[r["threshold"]]) == expected_jobs[r["threshold"]]:
                close_threshold(r["threshold"], previous_of[r["threshold"]])
        for threshold, previous, value in cases:
            line = lines[threshold]
            print(line, flush=True)
            if line.split()[-1] in ("CONTRADICTION", "PROOF-REJECTED"):
                failures += 1
        if arguments.sat_companions:
            futures = [(threshold, value, pool.submit(companion_sat, arguments.k, threshold, value, str(work_directory),
                                                      arguments.limit))
                       for threshold, previous, value in cases]
            print("companion k T target status solve_s witness", flush=True)
            for threshold, value, future in futures:
                status, elapsed, description = future.result()
                print(f"companion {arguments.k} {threshold} {value} {status} {elapsed:.1f} {description}", flush=True)
                if status == "UNSATISFIABLE" or "REJECTED" in description:
                    failures += 1
    if detail:
        detail.close()
    if summary:
        summary.close()
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
