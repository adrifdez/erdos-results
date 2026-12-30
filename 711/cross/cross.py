import importlib.util
import sys

def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module

first = load("first_checker", "first/check_witness.py")
second = load("second_checker", "second/check_witness.py")
patterns = [[23, 24, 25, 26, 27, 29], [23, 25, 26, 27, 28, 29]]
failures = 0
for n in (29, 30):
    checked = 0
    for line in open(f"second_lines_{n}.txt"):
        fields = dict(f.split("=", 1) for f in line.split()[2:] if "=" in f)
        a = int(line.split()[1])
        moduli = [int(x) for x in fields["S"].split(".")]
        ok = first.is_obstacle(n, 68, a, moduli)
        system = first.find_system(n, 69, a)
        ok = ok and system is not None and first.is_system(n, 69, a, system)
        failures += not ok
        checked += 1
    print(f"n={n}: program 1 checker on program 2 list: {checked} windows, obstacle at t=68 and system at t=69, failures so far {failures}")
    checked = 0
    for line in open(f"first_starts_{n}.txt"):
        a = int(line)
        ok = any(second.is_obstacle(n, 68, a, s) for s in patterns)
        system = second.find_system(n, 69, a)
        ok = ok and system is not None and second.is_system(n, 69, a, system)
        failures += not ok
        checked += 1
    print(f"n={n}: program 2 checker on program 1 list: {checked} windows, obstacle at t=68 and system at t=69, failures so far {failures}")
print("TOTAL FAILURES", failures)
