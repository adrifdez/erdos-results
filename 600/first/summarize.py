import json
import sys
from pathlib import Path


def main():
    root = Path(sys.argv[1])
    n, k, min_edges = sys.argv[2:5]
    lines = (root / "cases.txt").read_text().split()
    specs = [lines[i:i + 6] for i in range(0, len(lines), 6)]
    rows, counts = [], {}
    totals = {"solve_seconds": 0.0, "drat_seconds": 0.0, "proof_bytes": 0}
    witnesses = []
    for spec in specs:
        name = "n{}_k{}_E{}_D{}".format(*spec[:4]) + ("" if spec[4] == "-" else f"_m{spec[4]}") + ("" if spec[5] == "-" else f"_j{spec[5]}")
        path = root / "cases" / f"{name}.json"
        record = json.loads(path.read_text()) if path.exists() else {"status": "MISSING"}
        status = record["status"]
        counts[status] = counts.get(status, 0) + 1
        for key in totals:
            totals[key] += record.get(key, 0) or 0
        if status == "SAT_CHECKED":
            witnesses.append(record["witness"])
        rows.append("\t".join(str(value) for value in (
            name, status, record.get("solve_seconds", ""), record.get("drat_seconds", ""),
            record.get("drat_verdict", ""), record.get("cnf_bytes", ""), record.get("cnf_sha256", ""),
            record.get("proof_bytes", ""), record.get("proof_sha256", ""), record.get("proof_kept", ""),
        )))
    header = "case\tstatus\tsolve_s\tdrat_s\tdrat_verdict\tcnf_bytes\tcnf_sha256\tproof_bytes\tproof_sha256\tproof_kept"
    (root / "table.tsv").write_text(header + "\n" + "\n".join(rows) + "\n")
    if witnesses:
        verdict = f"WITNESS: a graph on {n} vertices with at least {min_edges} edges and all book sizes in [1,{k}]: {witnesses[0]}"
    elif counts.get("UNSAT_VERIFIED", 0) == len(specs):
        verdict = f"PROVED: no graph on {n} vertices with at least {min_edges} edges has all book sizes in [1,{k}]"
    else:
        verdict = "INCOMPLETE: " + ", ".join(f"{key}={value}" for key, value in sorted(counts.items()))
    summary = [
        verdict,
        f"cases={len(specs)} " + " ".join(f"{key}={value}" for key, value in sorted(counts.items())),
        f"solve_seconds_total={totals['solve_seconds']:.1f} drat_seconds_total={totals['drat_seconds']:.1f} proof_bytes_total={totals['proof_bytes']}",
    ]
    (root / "summary.txt").write_text("\n".join(summary) + "\n")
    print("\n".join(summary))


if __name__ == "__main__":
    main()
