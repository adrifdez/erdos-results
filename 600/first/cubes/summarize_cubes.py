import hashlib
import itertools
import json
import sys
from pathlib import Path


def sha256(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        for block in iter(lambda: handle.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def main():
    cube_dir = Path(sys.argv[1])
    case_dir = Path(sys.argv[2])
    cases = sys.argv[3].split(",")
    pairs = [tuple(int(x) for x in item.split("-")) for item in sys.argv[4].split(",")]
    records = [json.loads(line) for line in (cube_dir / "cubes.jsonl").read_text().splitlines() if line.strip()]
    expected_labels = {"".join(bits) for bits in itertools.product("10", repeat=len(pairs))}
    failures = []
    lines = []
    totals = {"solve_seconds": 0.0, "drat_seconds": 0.0, "proof_bytes": 0}
    for case in cases:
        base = case_dir / f"{case}.cnf"
        base_hash = sha256(base)
        mapping = json.load(open(case_dir / f"{case}.cnf.map"))
        edge_var = {(min(u, v), max(u, v)): var for u, v, var in mapping["edges"]}
        variables = [edge_var[pair] for pair in pairs]
        own = [r for r in records if r["case"] == case]
        labels = [r["cube"] for r in own]
        if len(labels) != len(set(labels)):
            failures.append(f"{case}: duplicate cube records")
        if set(labels) != expected_labels:
            failures.append(f"{case}: cubes missing {sorted(expected_labels - set(labels))[:5]}")
        case_totals = {"solve_seconds": 0.0, "drat_seconds": 0.0, "proof_bytes": 0}
        slowest = 0.0
        for record in own:
            label = record["cube"]
            literals = [var if bit == "1" else -var for bit, var in zip(label, variables)]
            if record["literals"] != literals:
                failures.append(f"{case} {label}: literals {record['literals']} expected {literals}")
            if record["base_sha256"] != base_hash:
                failures.append(f"{case} {label}: base CNF hash differs from the case CNF")
            if record["status"] != "UNSAT_VERIFIED" or record.get("drat_verdict") != "s VERIFIED":
                failures.append(f"{case} {label}: status {record['status']} verdict {record.get('drat_verdict')}")
            for key in case_totals:
                case_totals[key] += record.get(key) or 0
            slowest = max(slowest, record.get("solve_seconds") or 0)
        for key in totals:
            totals[key] += case_totals[key]
        lines.append(
            f"{case}\tcnf_sha256={base_hash}\tcubes={len(own)}\tvariables={variables}\t"
            f"solve_s={case_totals['solve_seconds']:.1f}\tdrat_s={case_totals['drat_seconds']:.1f}\t"
            f"proof_bytes={case_totals['proof_bytes']}\tslowest_solve_s={slowest:.1f}"
        )
    verdict = "ALL CUBES UNSAT_VERIFIED" if not failures else "FAILURES"
    out = [verdict] + lines + [
        f"total cubes={len(records)} solve_seconds={totals['solve_seconds']:.1f} drat_seconds={totals['drat_seconds']:.1f} proof_bytes={totals['proof_bytes']}"
    ] + failures
    print("\n".join(out))
    return 0 if not failures else 1


if __name__ == "__main__":
    sys.exit(main())
