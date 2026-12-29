import itertools
import json
import sys
from pathlib import Path


def read_cnf(path):
    header = None
    body = []
    with open(path) as handle:
        for line in handle:
            if line.startswith("c"):
                continue
            if line.startswith("p "):
                header = line.split()
                continue
            body.append(line)
    return int(header[2]), int(header[3]), body


def main():
    cnf_path, map_path, out_dir = sys.argv[1], sys.argv[2], Path(sys.argv[3])
    pairs = [tuple(int(x) for x in item.split("-")) for item in sys.argv[4].split(",")]
    mapping = json.load(open(map_path))
    edge_var = {(min(u, v), max(u, v)): var for u, v, var in mapping["edges"]}
    variables = [edge_var[(min(u, v), max(u, v))] for u, v in pairs]
    num_vars, num_clauses, body = read_cnf(cnf_path)
    text = "".join(body)
    out_dir.mkdir(parents=True, exist_ok=True)
    manifest = []
    for signs in itertools.product((1, -1), repeat=len(variables)):
        literals = [sign * var for sign, var in zip(signs, variables)]
        label = "".join("1" if sign > 0 else "0" for sign in signs)
        target = out_dir / f"cube_{label}.cnf"
        with open(target, "w") as handle:
            handle.write(f"p cnf {num_vars} {num_clauses + len(literals)}\n")
            handle.write(text)
            for literal in literals:
                handle.write(f"{literal} 0\n")
        manifest.append({"label": label, "literals": literals})
    json.dump({"source": str(cnf_path), "pairs": pairs, "variables": variables, "cubes": manifest}, open(out_dir / "manifest.json", "w"), indent=1)
    print(len(manifest), "cubes on variables", variables)


main()
