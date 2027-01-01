import json
import os
import subprocess
import sys
import threading
from concurrent.futures import ThreadPoolExecutor

BINARY = os.environ.get("DFS_BINARY", "./dfs1189")


def parse(output):
    record = {}
    for line in output.splitlines():
        key, _, value = line.partition(" ")
        if key in ("period", "nodes"):
            record[key] = int(value)
        elif key == "seconds":
            record[key] = float(value)
        elif key == "verdict":
            record["verdict"] = value
        elif key == "residues":
            record["residues"] = {p.split(":")[0]: int(p.split(":")[1]) for p in value.split()}
    return record


def covers(moduli, residues):
    period = 1
    for m in moduli:
        a, b = period, m
        while b:
            a, b = b, a % b
        period = period * m // a
    return all(any(t % m == residues[str(m)] for m in moduli) for t in range(period))


def decide(moduli, tag):
    result = subprocess.run(["nice", "-n", "19", BINARY] + [str(m) for m in moduli], capture_output=True, text=True)
    record = {"tag": tag, "moduli": moduli}
    record.update(parse(result.stdout))
    if record.get("verdict") == "COVERS" and not covers(moduli, record["residues"]):
        record["verdict"] = "ERROR_BAD_WITNESS"
    if record.get("verdict") not in ("COVERS", "NO_COVER", "ERROR_BAD_WITNESS"):
        record["verdict"] = "ERROR"
        record["stderr"] = result.stderr[-500:]
    return record


class Ledger:
    def __init__(self, path):
        self.path = path
        self.lock = threading.Lock()
        self.done = {}
        if os.path.exists(path):
            for line in open(path):
                if line.strip():
                    record = json.loads(line)
                    self.done[record["tag"]] = record

    def run(self, moduli, tag):
        if tag in self.done:
            return self.done[tag]
        record = decide(moduli, tag)
        with self.lock:
            self.done[tag] = record
            with open(self.path, "a") as handle:
                handle.write(json.dumps(record) + "\n")
            print(json.dumps({k: record.get(k) for k in ("tag", "verdict", "nodes", "seconds")}), flush=True)
        return record


def main(candidate_path, out_dir, threads):
    os.makedirs(out_dir, exist_ok=True)
    candidates = []
    for line in open(candidate_path):
        parts = line.split()
        if parts and not parts[0].startswith("#"):
            candidates.append((parts[0], sorted(int(x) for x in parts[1:])))
    ledger = Ledger(os.path.join(out_dir, "decisions.jsonl"))
    reducible = {}

    def removal(name, moduli, s):
        if name in reducible:
            return None
        record = ledger.run([m for m in moduli if m != s], f"{name}_minus{s}")
        if record["verdict"] == "COVERS":
            reducible[name] = s
        return record

    with ThreadPoolExecutor(threads) as pool:
        full = dict(zip([n for n, _ in candidates], pool.map(lambda c: ledger.run(c[1], f"{c[0]}_full"), candidates)))
    with ThreadPoolExecutor(threads) as pool:
        futures = []
        for name, moduli in candidates:
            if full[name]["verdict"] == "COVERS":
                for s in moduli:
                    futures.append((name, s, pool.submit(removal, name, moduli, s)))
        removals = [(name, s, f.result()) for name, s, f in futures]
    summary = []
    for name, moduli in candidates:
        top = full[name]["verdict"]
        done = [(s, r) for n, s, r in removals if n == name and r is not None]
        if top == "NO_COVER":
            status = "NOT_COVERING"
        elif top != "COVERS":
            status = "ERROR"
        elif any(r["verdict"] == "COVERS" for _, r in done):
            status = "REDUCIBLE"
        elif len(done) == len(moduli) and all(r["verdict"] == "NO_COVER" for _, r in done):
            status = "IRREDUCIBLE"
        else:
            status = "ERROR"
        line = {"candidate": name, "size": len(moduli), "max": max(moduli), "status": status}
        if status == "REDUCIBLE":
            line["covering_subset_without"] = [s for s, r in done if r["verdict"] == "COVERS"]
        if status in ("REDUCIBLE", "IRREDUCIBLE", "NOT_COVERING"):
            line["nodes"] = sum(r.get("nodes", 0) for _, r in done) + full[name].get("nodes", 0)
        summary.append(line)
        print("SUMMARY " + json.dumps(line), flush=True)
    with open(os.path.join(out_dir, "summary.json"), "w") as handle:
        json.dump(summary, handle, indent=1)


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 8)
