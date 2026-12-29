import subprocess
import sys
import tempfile
from itertools import combinations
from pathlib import Path

HERE = Path(__file__).resolve().parent
FIRST_CHECKER = HERE / "first" / "check_graph.py"
SECOND_CHECKER = HERE / "second" / "checker.py"
MAX_BOOK = 3
SAME_GRAPH_PAIRS = [
    (HERE / "data" / "witness_n17_e71.txt", HERE / "data" / "witness_n17_e71.p1.txt"),
    (HERE / "data" / "witness_n16_e64.txt", HERE / "data" / "witness_n16_e64.p1.txt"),
]
WITNESSES = [
    ("n = 17, program 2", HERE / "data" / "witness_n17_e71.txt", 71),
    ("n = 16, program 2, 8-regular", HERE / "data" / "witness_n16_e64.txt", 64),
    ("n = 16, program 1, local search", HERE / "first" / "witness" / "n16_k3_E64.txt", 64),
    ("n = 16, program 1, SAT", HERE / "first" / "witness" / "n16_k3_E64_sat.txt", 64),
]
outcomes = []


def record(ok, text):
    outcomes.append(ok)
    print(f"{'PASS' if ok else 'FAIL'} {text}", flush=True)


def read_graph(path):
    tokens = path.read_text().split()
    if tokens[0] == "n":
        vertices, numbers = int(tokens[1]), [int(t) for t in tokens[2:]]
    else:
        vertices, numbers = int(tokens[0]), [int(t) for t in tokens[2:]]
        if 2 * int(tokens[1]) != len(numbers):
            raise ValueError(f"{path}: header does not match the edge list")
    return vertices, list(zip(numbers[0::2], numbers[1::2]))


def write_first_format(path, vertices, edges):
    path.write_text(f"n {vertices}\n" + "".join(f"{u} {v}\n" for u, v in edges))


def write_second_format(path, vertices, edges):
    path.write_text(f"{vertices} {len(edges)}\n" + "".join(f"{u} {v}\n" for u, v in edges))


def first_verdict(path, claimed):
    result = subprocess.run([sys.executable, str(FIRST_CHECKER), str(path), str(MAX_BOOK), str(claimed)], capture_output=True, text=True)
    lines = result.stdout.strip().splitlines()
    return result.returncode == 0 and lines[-1:] == ["VALID"], " ".join(lines[:1] + lines[-1:])


def second_verdict(path, claimed):
    result = subprocess.run([sys.executable, str(SECOND_CHECKER), str(path), str(MAX_BOOK), str(claimed)], capture_output=True, text=True)
    line = result.stdout.strip()
    return result.returncode == 0 and line.startswith("ACCEPT"), line


def both_verdicts(scratch, vertices, edges, claimed):
    first_file = scratch / "first_format.txt"
    second_file = scratch / "second_format.txt"
    write_first_format(first_file, vertices, edges)
    write_second_format(second_file, vertices, edges)
    return first_verdict(first_file, claimed), second_verdict(second_file, claimed)


def check_witness(scratch, label, path, claimed):
    name = path.relative_to(HERE)
    vertices, edges = read_graph(path)
    (first_ok, first_text), (second_ok, second_text) = both_verdicts(scratch, vertices, edges, claimed)
    record(first_ok, f"program 1's checker accepts {name} ({label}) with {claimed} edges claimed: {first_text}")
    record(second_ok, f"program 2's checker accepts {name} ({label}) with {claimed} edges claimed: {second_text}")
    (first_ok, _), (second_ok, _) = both_verdicts(scratch, vertices, edges[1:], claimed)
    record(not first_ok and not second_ok, f"both checkers reject {name} with its first edge removed and {claimed} edges claimed")
    present = {frozenset(edge) for edge in edges}
    non_edges = [(u, v) for u, v in combinations(range(vertices), 2) if frozenset((u, v)) not in present]
    rejected = 0
    for extra in non_edges:
        (first_ok, _), (second_ok, _) = both_verdicts(scratch, vertices, edges + [extra], claimed + 1)
        rejected += not first_ok and not second_ok
    record(rejected == len(non_edges), f"both checkers reject all {len(non_edges)} graphs made by adding one non-edge to {name} ({rejected} rejected)")


def main():
    for second_format, first_format in SAME_GRAPH_PAIRS:
        same = read_graph(second_format) == read_graph(first_format)
        record(same, f"{second_format.relative_to(HERE)} and {first_format.relative_to(HERE)} list the same edges")
    with tempfile.TemporaryDirectory() as folder:
        for label, path, claimed in WITNESSES:
            check_witness(Path(folder), label, path, claimed)
    print(f"RESULT {sum(outcomes)}/{len(outcomes)} checks as expected" + ("" if all(outcomes) else ", FAILURES"))
    sys.exit(0 if all(outcomes) else 1)


if __name__ == "__main__":
    main()
