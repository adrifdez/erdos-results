import hashlib
import json
import os
import shutil
import subprocess
import sys
import threading
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
CADICAL = os.environ.get("CADICAL", str(Path.home() / "jobs/tools/cadical/build/cadical"))
DRAT_TRIM = os.environ.get("DRAT_TRIM", str(Path.home() / "jobs/tools/drat-trim/drat-trim"))
MIN_FREE_BYTES = int(float(os.environ.get("MIN_FREE_GB", "6")) * 1024**3)
WORKERS = int(os.environ.get("WORKERS", "14"))
CPUS = os.environ.get("CPUS", "8-27")
lock = threading.Lock()


def sha256(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        for block in iter(lambda: handle.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def wait_for_disk():
    while os.statvfs(HERE).f_bavail * os.statvfs(HERE).f_frsize < MIN_FREE_BYTES:
        time.sleep(60)


def done_labels(log_path):
    finished = set()
    if log_path.exists():
        for line in log_path.read_text().splitlines():
            record = json.loads(line)
            if record["status"] in ("UNSAT_VERIFIED", "SAT_FOUND"):
                finished.add((record["case"], record["cube"]))
    return finished


def run_cube(case, cube, literals, base_cnf, header, body_path, log_path):
    wait_for_disk()
    work = HERE / "work"
    cnf = work / f"{case}_{cube}.cnf"
    proof = work / f"{case}_{cube}.drat"
    with open(cnf, "w") as handle:
        handle.write(f"p cnf {header[0]} {header[1] + len(literals)}\n")
        with open(body_path) as body:
            shutil.copyfileobj(body, handle)
        for literal in literals:
            handle.write(f"{literal} 0\n")
    record = {"case": case, "cube": cube, "literals": literals, "base_sha256": sha256(base_cnf), "cnf_sha256": sha256(cnf)}
    start = time.time()
    solved = subprocess.run(["taskset", "-c", CPUS, "nice", "-n", "19", CADICAL, "-q", str(cnf), str(proof)], capture_output=True, text=True)
    record["solve_seconds"] = round(time.time() - start, 2)
    answer = [line for line in solved.stdout.splitlines() if line.startswith("s ")]
    record["solver"] = answer[-1] if answer else f"none exit {solved.returncode}"
    if record["solver"] == "s UNSATISFIABLE":
        record["proof_bytes"] = proof.stat().st_size
        record["proof_sha256"] = sha256(proof)
        start = time.time()
        checked = subprocess.run(["taskset", "-c", CPUS, "nice", "-n", "19", DRAT_TRIM, str(cnf), str(proof), "-t", "2000000", "-w"], capture_output=True, text=True)
        record["drat_seconds"] = round(time.time() - start, 2)
        verdicts = [line for line in checked.stdout.splitlines() if line.startswith("s ")]
        record["drat_verdict"] = verdicts[-1] if verdicts else "none"
        record["status"] = "UNSAT_VERIFIED" if record["drat_verdict"] == "s VERIFIED" else "UNSAT_PROOF_REJECTED"
    elif record["solver"] == "s SATISFIABLE":
        (HERE / "sat").mkdir(exist_ok=True)
        (HERE / "sat" / f"{case}_{cube}.out").write_text(solved.stdout)
        record["status"] = "SAT_FOUND"
    else:
        record["status"] = "ERROR"
    proof.unlink(missing_ok=True)
    cnf.unlink(missing_ok=True)
    with lock:
        with open(log_path, "a") as handle:
            handle.write(json.dumps(record) + "\n")
    print(case, cube, record["status"], record["solve_seconds"], record.get("drat_seconds"), flush=True)


def main():
    cases = sys.argv[1].split(",")
    pairs = sys.argv[2]
    log_path = HERE / "cubes.jsonl"
    (HERE / "work").mkdir(exist_ok=True)
    finished = done_labels(log_path)
    jobs = []
    for case in cases:
        base_cnf = HERE / "base" / f"{case}.cnf"
        base_map = HERE / "base" / f"{case}.cnf.map"
        manifest_dir = HERE / "manifests" / case
        if not (manifest_dir / "manifest.json").exists():
            subprocess.run([sys.executable, str(HERE / "make_cubes.py"), str(base_cnf), str(base_map), str(manifest_dir), pairs], check=True)
            for extra in manifest_dir.glob("cube_*.cnf"):
                extra.unlink()
        manifest = json.loads((manifest_dir / "manifest.json").read_text())
        header = None
        body_path = HERE / "base" / f"{case}.body"
        if not body_path.exists():
            with open(base_cnf) as source, open(body_path, "w") as target:
                for line in source:
                    if line.startswith("c"):
                        continue
                    if line.startswith("p "):
                        continue
                    target.write(line)
        with open(base_cnf) as source:
            for line in source:
                if line.startswith("p "):
                    parts = line.split()
                    header = (int(parts[2]), int(parts[3]))
                    break
        for cube in manifest["cubes"]:
            if (case, cube["label"]) not in finished:
                jobs.append((case, cube["label"], cube["literals"], base_cnf, header, body_path, log_path))
    jobs.sort(key=lambda job: -job[1].count("1"))
    print(len(jobs), "cubes to run", flush=True)
    with ThreadPoolExecutor(max_workers=WORKERS) as pool:
        for job in jobs:
            pool.submit(run_cube, *job)


main()
