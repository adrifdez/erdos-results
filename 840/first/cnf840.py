import argparse
import itertools
import os
import subprocess
import sys
import tempfile


class Formula:
    def __init__(self):
        self.variable_count = 0
        self.clauses = []

    def new_variable(self):
        self.variable_count += 1
        return self.variable_count

    def add(self, *literals):
        self.clauses.append(literals)

    def write(self, path, header_lines):
        with open(path, "w") as handle:
            for line in header_lines:
                handle.write(f"c {line}\n")
            handle.write(f"p cnf {self.variable_count} {len(self.clauses)}\n")
            for clause in self.clauses:
                handle.write(" ".join(map(str, clause)) + " 0\n")


def at_most(formula, literals, bound):
    count = len(literals)
    if bound < 0:
        contradiction = formula.new_variable()
        formula.add(contradiction)
        formula.add(-contradiction)
        return
    if bound >= count:
        return
    if bound == 0:
        for literal in literals:
            formula.add(-literal)
        return
    registers = [[formula.new_variable() for _ in range(bound)] for _ in range(count - 1)]
    formula.add(-literals[0], registers[0][0])
    for j in range(1, bound):
        formula.add(-registers[0][j])
    for i in range(1, count - 1):
        formula.add(-literals[i], registers[i][0])
        formula.add(-registers[i - 1][0], registers[i][0])
        for j in range(1, bound):
            formula.add(-literals[i], -registers[i - 1][j - 1], registers[i][j])
            formula.add(-registers[i - 1][j], registers[i][j])
        formula.add(-literals[i], -registers[i - 1][bound - 1])
    formula.add(-literals[count - 1], -registers[count - 2][bound - 1])


def at_least(formula, literals, bound):
    at_most(formula, [-literal for literal in literals], len(literals) - bound)


def build_core(k, box, target):
    formula = Formula()
    member = [formula.new_variable() for _ in range(box)]
    formula.add(member[0])
    pair = {}
    for i in range(box):
        for j in range(i + 1, box):
            variable = formula.new_variable()
            pair[i, j] = variable
            formula.add(-variable, member[i])
            formula.add(-variable, member[j])
    sum_present = []
    for t in range(2 * box - 1):
        variable = formula.new_variable()
        sum_present.append(variable)
        witnesses = [pair[i, t - i] for i in range(max(0, t - box + 1), (t + 1) // 2)]
        if t % 2 == 0:
            witnesses.append(member[t // 2])
        formula.add(-variable, *witnesses)
    at_most(formula, member, k)
    at_least(formula, member, k)
    at_least(formula, sum_present, target)
    return formula, member


def build(k, box, target, symmetry):
    formula, member = build_core(k, box, target)
    if symmetry:
        add_reflection_breaking(formula, member, box)
    return formula, member


def build_diameter(k, diameter, target, second=None, penultimate=None):
    formula, member = build_core(k, diameter + 1, target)
    formula.add(member[diameter])
    if second is None:
        add_fixed_diameter_reflection_breaking(formula, member, diameter)
        return formula, member
    for i in range(1, second):
        formula.add(-member[i])
    formula.add(member[second])
    top = diameter - second if penultimate is None else penultimate
    if penultimate is not None:
        formula.add(member[penultimate])
    for i in range(top + 1, diameter):
        formula.add(-member[i])
    return formula, member


def cubes_for_diameter(k, diameter, split):
    if split == "none":
        return [(None, None)]
    seconds = range(1, diameter // 2 + 1)
    if split == "second" or k == 3:
        return [(second, None) for second in seconds if k > 3 or 2 * second <= diameter]
    return [(second, penultimate) for second in seconds
            for penultimate in range(second + k - 3, diameter - second + 1)]


def add_fixed_diameter_reflection_breaking(formula, member, diameter):
    prefix_hit = {}
    for g in range(1, diameter):
        variable = formula.new_variable()
        prefix_hit[g] = variable
        if g == 1:
            formula.add(-variable, member[1])
        else:
            formula.add(-variable, prefix_hit[g - 1], member[g])
    for j in range(1, diameter):
        if diameter - j <= j:
            break
        formula.add(-member[diameter - j], prefix_hit[j])


def add_reflection_breaking(formula, member, box):
    is_maximum = {}
    for w in range(1, box):
        variable = formula.new_variable()
        is_maximum[w] = variable
        formula.add(-member[w], *[member[u] for u in range(w + 1, box)], variable)
    prefix_hit = {}
    for g in range(1, box):
        variable = formula.new_variable()
        prefix_hit[g] = variable
        if g == 1:
            formula.add(-variable, member[1])
        else:
            formula.add(-variable, prefix_hit[g - 1], member[g])
    for w in range(2, box):
        for i in range(1, w):
            if i <= w - i:
                continue
            formula.add(-is_maximum[w], -member[i], prefix_hit[w - i])


def sumset_size(elements):
    return len({a + b for a in elements for b in elements})


def parse_solver_output(text):
    status = None
    values = set()
    for line in text.splitlines():
        if line.startswith("s "):
            status = line.split()[1]
        elif line.startswith("v "):
            values.update(int(x) for x in line.split()[1:] if int(x) > 0)
    return status, values


def chosen_set(text, box):
    _, values = parse_solver_output(text)
    return sorted(i for i in range(box) if (i + 1) in values)


def decode(k, box, target, solver_output):
    with open(solver_output) as handle:
        text = handle.read()
    status, _ = parse_solver_output(text)
    if status != "SATISFIABLE":
        print(f"status {status}")
        return 1
    chosen = chosen_set(text, box)
    size = sumset_size(chosen)
    ok = len(chosen) == k and chosen[0] == 0 and chosen[-1] <= box - 1 and size >= target
    print(f"witness {' '.join(map(str, chosen))} size={len(chosen)} sumset={size} target={target} {'OK' if ok else 'BAD'}")
    return 0 if ok else 1


def brute_force_maximum(k, box):
    return max(sumset_size((0,) + rest) for rest in itertools.combinations(range(1, box), k - 1))


def brute_force_diameter(k, diameter):
    return max(sumset_size((0, *rest, diameter)) for rest in itertools.combinations(range(1, diameter), k - 2))


def solve_status(solver, formula):
    with tempfile.TemporaryDirectory() as directory:
        path = os.path.join(directory, "f.cnf")
        formula.write(path, [])
        result = subprocess.run([solver, "-q", path], capture_output=True, text=True)
    return parse_solver_output(result.stdout)[0]


def self_test(solver):
    mismatches = 0
    cases = 0
    for k in range(3, 6):
        for box in range(k, 10):
            best = brute_force_maximum(k, box)
            for target in (best - 1, best, best + 1):
                for symmetry in (False, True):
                    formula, _ = build(k, box, target, symmetry)
                    expected = "SATISFIABLE" if target <= best else "UNSATISFIABLE"
                    status = solve_status(solver, formula)
                    cases += 1
                    if status != expected:
                        mismatches += 1
                        print(f"mismatch k={k} box={box} target={target} symmetry={symmetry}: {status}")
    for k in range(3, 6):
        for diameter in range(k - 1, 11):
            best = brute_force_diameter(k, diameter)
            for target in (best - 1, best, best + 1):
                expected = "SATISFIABLE" if target <= best else "UNSATISFIABLE"
                formula, _ = build_diameter(k, diameter, target)
                status = solve_status(solver, formula)
                cases += 1
                if status != expected:
                    mismatches += 1
                    print(f"mismatch k={k} D={diameter} target={target}: {status}")
                for split in ("second", "pair"):
                    cube_statuses = [solve_status(solver, build_diameter(k, diameter, target, *cube)[0])
                                     for cube in cubes_for_diameter(k, diameter, split)]
                    cases += len(cube_statuses)
                    combined = "SATISFIABLE" if "SATISFIABLE" in cube_statuses else "UNSATISFIABLE"
                    if combined != expected:
                        mismatches += 1
                        print(f"mismatch {split} cubes k={k} D={diameter} target={target}: {combined}")
    print(f"selftest {cases} formulas, {mismatches} mismatches")
    return 1 if mismatches else 0


def main():
    parser = argparse.ArgumentParser()
    commands = parser.add_subparsers(dest="command", required=True)
    generate = commands.add_parser("generate")
    generate.add_argument("k", type=int)
    generate.add_argument("box", type=int)
    generate.add_argument("target", type=int)
    generate.add_argument("output")
    generate.add_argument("--symmetry", action="store_true")
    fixed = commands.add_parser("generate-diameter")
    fixed.add_argument("k", type=int)
    fixed.add_argument("diameter", type=int)
    fixed.add_argument("target", type=int)
    fixed.add_argument("output")
    fixed.add_argument("--second", type=int, default=None)
    fixed.add_argument("--penultimate", type=int, default=None)
    decoder = commands.add_parser("decode")
    decoder.add_argument("k", type=int)
    decoder.add_argument("box", type=int)
    decoder.add_argument("target", type=int)
    decoder.add_argument("solver_output")
    tester = commands.add_parser("selftest")
    tester.add_argument("solver")
    arguments = parser.parse_args()
    if arguments.command == "selftest":
        sys.exit(self_test(arguments.solver))
    if arguments.command == "generate-diameter":
        formula, _ = build_diameter(arguments.k, arguments.diameter, arguments.target, arguments.second,
                                    arguments.penultimate)
        description = (f"cube second={arguments.second} penultimate={arguments.penultimate}"
                       if arguments.second else "reflection breaking on")
        formula.write(
            arguments.output,
            [
                f"exists A with min 0, max {arguments.diameter}, |A| = {arguments.k}, |A+A| >= {arguments.target}",
                description,
            ],
        )
        return
    if arguments.command == "generate":
        if arguments.k < 3 or arguments.box < arguments.k:
            sys.exit("need k >= 3 and box >= k")
        formula, _ = build(arguments.k, arguments.box, arguments.target, arguments.symmetry)
        formula.write(
            arguments.output,
            [
                f"exists A subset of {{0..{arguments.box - 1}}} with 0 in A, |A| = {arguments.k}, |A+A| >= {arguments.target}",
                f"reflection breaking {'on' if arguments.symmetry else 'off'}",
            ],
        )
        return
    sys.exit(decode(arguments.k, arguments.box, arguments.target, arguments.solver_output))


if __name__ == "__main__":
    main()
