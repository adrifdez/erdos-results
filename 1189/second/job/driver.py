import os
import re
import subprocess
import sys
import threading
import time
from concurrent.futures import ThreadPoolExecutor

BASE_LCM = int(os.environ.get("BASE_LCM", "5040"))
BASE_MAX = int(os.environ.get("BASE_MAX", "80"))
BASE_SET = [d for d in range(2, BASE_MAX + 1) if BASE_LCM % d == 0]
labels = {}
BINARY = os.environ.get("COVER_BINARY", "./cover")
OUT = os.environ.get("OUT_DIR", "out")
JOBS = int(os.environ.get("JOBS", "8"))
TIME_LIMIT = os.environ.get("TIME_LIMIT", "0")
SEARCH_OPTIONS = os.environ.get("SEARCH_OPTIONS", "--prefix 13").split()


def load_candidates(path):
    candidates = []
    with open(path) as handle:
        for line in handle:
            parts = line.split()
            if not parts or parts[0].startswith("#"):
                continue
            removed = sorted(int(v) for v in parts[1:])
            labels[parts[0]] = f"W({BASE_MAX}) of {BASE_LCM} minus " + "{" + ",".join(map(str, removed)) + "}"
            candidates.append((parts[0], [d for d in BASE_SET if d not in removed]))
    return candidates


def result_path(name, removed):
    suffix = "full" if removed is None else f"minus_{removed}"
    return os.path.join(OUT, f"{name}_{suffix}.txt")


def read_verdict(path):
    if not os.path.exists(path):
        return None
    with open(path) as handle:
        text = handle.read()
    match = re.search(r"verdict=(\S+)", text)
    return match.group(1) if match else None


class Runner:
    def __init__(self):
        self.lock = threading.Lock()
        self.reducible = set()
        self.processes = {}

    def decide(self, name, moduli, removed):
        path = result_path(name, removed)
        if read_verdict(path) in ("COVERS", "NOT_COVERING"):
            return read_verdict(path)
        with self.lock:
            if removed is not None and name in self.reducible:
                return "SKIPPED"
        subset = moduli if removed is None else [m for m in moduli if m != removed]
        command = [BINARY, *SEARCH_OPTIONS, "--time", TIME_LIMIT, "solve", *map(str, subset)]
        started = time.time()
        process = subprocess.Popen(command, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        with self.lock:
            self.processes[(name, removed)] = process
        stdout, stderr = process.communicate()
        with self.lock:
            self.processes.pop((name, removed), None)
        if process.returncode < 0 and removed is not None and name in self.reducible:
            return "STOPPED"
        if process.returncode not in (0, 2):
            sys.stderr.write(f"{name} {removed}: exit {process.returncode} {stderr.strip()[:200]}\n")
            return "ERROR"
        verdict = re.search(r"verdict=(\S+)", stdout).group(1)
        label = "full" if removed is None else f"minus={removed}"
        line = f"candidate={name} {label} {stdout.strip()}\n"
        if verdict in ("COVERS", "NOT_COVERING"):
            temporary = path + ".tmp"
            with open(temporary, "w") as handle:
                handle.write(line)
            os.replace(temporary, path)
        sys.stdout.write(f"{time.strftime('%H:%M:%S')} {name} {label} {verdict} {time.time() - started:.1f}s\n")
        sys.stdout.flush()
        if removed is not None and verdict == "COVERS":
            with self.lock:
                self.reducible.add(name)
                for (other, other_removed), other_process in list(self.processes.items()):
                    if other == name and other_removed is not None:
                        other_process.kill()
        return verdict


def summarize(candidates):
    lines = []
    for name, moduli in candidates:
        head = f"{name} [{labels[name]}]"
        full = read_verdict(result_path(name, None))
        if full == "NOT_COVERING":
            lines.append(f"{head} NOT_COVERING")
            continue
        if full != "COVERS":
            lines.append(f"{head} INCOMPLETE full set undecided")
            continue
        covering = [m for m in moduli if read_verdict(result_path(name, m)) == "COVERS"]
        if covering:
            m = covering[0]
            subset = [x for x in moduli if x != m]
            lines.append(f"{head} REDUCIBLE covering_subset_without={m} subset={','.join(map(str, subset))} residues_in={result_path(name, m)}")
            continue
        undecided = [m for m in moduli if read_verdict(result_path(name, m)) != "NOT_COVERING"]
        if undecided:
            lines.append(f"{head} INCOMPLETE removals undecided: {undecided}")
        else:
            lines.append(f"{head} IRREDUCIBLE")
    with open(os.path.join(OUT, "summary.txt"), "w") as handle:
        handle.write("\n".join(lines) + "\n")
    print("\n".join(lines))


def main():
    os.makedirs(OUT, exist_ok=True)
    candidates = load_candidates(sys.argv[1] if len(sys.argv) > 1 else "candidates.txt")
    runner = Runner()
    with ThreadPoolExecutor(JOBS) as pool:
        list(pool.map(lambda c: runner.decide(c[0], c[1], None), candidates))
    tasks = []
    for name, moduli in candidates:
        if read_verdict(result_path(name, None)) != "COVERS":
            continue
        if any(read_verdict(result_path(name, m)) == "COVERS" for m in moduli):
            runner.reducible.add(name)
            continue
        for m in sorted(moduli, reverse=True):
            tasks.append((name, moduli, m))
    with ThreadPoolExecutor(JOBS) as pool:
        list(pool.map(lambda t: runner.decide(*t), tasks))
    summarize(candidates)


if __name__ == "__main__":
    main()
