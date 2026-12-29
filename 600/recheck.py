import argparse
import json
import lzma
import random
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from pathlib import Path

HERE = Path(__file__).resolve().parent
MAX_BOOK = 3


@dataclass(frozen=True)
class Run:
    n: int
    min_edges: int

    @property
    def first_prefix(self):
        return f"n{self.n}_k{MAX_BOOK}_E{self.min_edges}_"

    @property
    def first_records_folder(self):
        return HERE / "logs" / f"first_n{self.n}" / "cases"

    @property
    def second_records_file(self):
        return HERE / "logs" / f"second_n{self.n}" / "results.jsonl.xz"


RUNS = {16: Run(16, 65), 17: Run(17, 72)}


def first_records(run):
    records = {}
    for path in run.first_records_folder.glob("*.json"):
        record = json.loads(path.read_text())
        records[record["case"]] = record
    return records


def second_records(run):
    if not run.second_records_file.exists():
        return {}
    with lzma.open(run.second_records_file, "rt") as handle:
        return {record["case"]: record for record in map(json.loads, handle)}


def first_arguments(name, run):
    fields = {part[0]: part[1:] for part in name[len(run.first_prefix):].split("_")}
    arguments = [str(run.n), str(MAX_BOOK), str(run.min_edges), fields["D"]]
    if "m" in fields or "j" in fields:
        arguments.append(fields.get("m", "-"))
    if "j" in fields:
        arguments.append(fields["j"])
    return arguments


def rerun_first(name, run, scratch):
    root = scratch / "first"
    subprocess.run([sys.executable, str(HERE / "first" / "solve_case.py"), str(root)] + first_arguments(name, run), capture_output=True, text=True)
    result = root / "cases" / f"{name}.json"
    if not result.exists():
        return {"status": "NO RESULT"}
    fresh = json.loads(result.read_text())
    fresh["verified"] = fresh.get("status") == "UNSAT_VERIFIED"
    fresh["check_seconds"] = fresh.get("drat_seconds")
    fresh["drat_trim"] = fresh.get("drat_verdict")
    return fresh


def rerun_second(name, run, scratch):
    out = scratch / "second" / "results"
    work = scratch / "second" / "work"
    out.mkdir(parents=True, exist_ok=True)
    work.mkdir(parents=True, exist_ok=True)
    completed = subprocess.run([sys.executable, str(HERE / "second" / "solve_case.py"), str(run.n), str(MAX_BOOK), name, str(out), str(work)], capture_output=True, text=True)
    lines = completed.stdout.strip().splitlines()
    if completed.returncode != 0 or not lines:
        return {"status": "NO RESULT"}
    fresh = json.loads(lines[-1])
    fresh["verified"] = fresh.get("status") == "UNSAT" and fresh.get("verified") is True
    return fresh


def compare(program, name, recorded, fresh):
    same_cnf = fresh.get("cnf_sha256") == recorded["cnf_sha256"]
    same_proof = fresh.get("proof_sha256") == recorded.get("proof_sha256")
    ok = bool(fresh.get("verified")) and same_cnf
    detail = (
        f"{fresh.get('status')}, {fresh.get('drat_trim')}, CNF SHA-256 {'as recorded' if same_cnf else 'DIFFERENT'}, "
        f"proof SHA-256 {'as recorded' if same_proof else 'different'} "
        f"(solve {fresh.get('solve_seconds')} s, drat-trim {fresh.get('check_seconds')} s)"
    )
    return ok, f"{'PASS' if ok else 'FAIL'} {program} {name}: {detail}"


def recorded_cost(record):
    return record.get("solve_seconds", 0) + record.get("check_seconds", record.get("drat_seconds", 0))


def select(records, args, run):
    names = sorted(records)
    if args.all:
        return names
    chosen = []
    if args.sample:
        chosen += random.Random(args.seed).sample(names, min(args.sample, len(names)))
    if args.slowest:
        chosen += sorted(names, key=lambda name: recorded_cost(records[name]), reverse=True)[: args.slowest]
    for name in args.cases:
        full = name if args.program == "second" or name.startswith(run.first_prefix) else run.first_prefix + name
        if full not in records:
            sys.exit(f"unknown case {name}")
        chosen.append(full)
    return list(dict.fromkeys(chosen))


def main():
    parser = argparse.ArgumentParser(description="Solve some recorded cases again and compare them with the records.")
    parser.add_argument("program", choices=["first", "second"])
    parser.add_argument("cases", nargs="*", help="case names; for program 1 without the prefix nN_k3_EE_ (e.g. D12, D9_m13_j15, D10_j5)")
    parser.add_argument("--n", type=int, choices=sorted(RUNS), default=17, help="17 for the claim (E = 72), 16 for the reproduction (E = 65)")
    parser.add_argument("--sample", type=int, default=0, help="number of random cases")
    parser.add_argument("--seed", type=int, default=1)
    parser.add_argument("--slowest", type=int, default=0, help="number of the slowest recorded cases")
    parser.add_argument("--all", action="store_true")
    parser.add_argument("--workers", type=int, default=4)
    args = parser.parse_intermixed_args()
    run = RUNS[args.n]
    records = first_records(run) if args.program == "first" else second_records(run)
    if not records:
        sys.exit(f"no records of program {1 if args.program == 'first' else 2} for n = {run.n} in this folder")
    rerun = rerun_first if args.program == "first" else rerun_second
    chosen = select(records, args, run)
    if not chosen:
        sys.exit("no case selected")
    scratch = Path(tempfile.mkdtemp(prefix="recheck600-"))
    try:
        with ThreadPoolExecutor(max_workers=args.workers) as pool:
            fresh_records = pool.map(lambda name: rerun(name, run, scratch), chosen)
            outcomes = []
            for name, fresh in zip(chosen, fresh_records):
                ok, line = compare(args.program, name, records[name], fresh)
                outcomes.append(ok)
                print(line, flush=True)
    finally:
        shutil.rmtree(scratch, ignore_errors=True)
    print(f"RESULT {sum(outcomes)}/{len(outcomes)} cases UNSAT again, proof verified by drat-trim, CNF identical to the recorded one")
    sys.exit(0 if all(outcomes) else 1)


if __name__ == "__main__":
    main()
