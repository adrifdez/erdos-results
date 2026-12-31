import importlib.util


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


first = load("first_checker", "first/check_witness.py")
second = load("second_checker", "second/check_witness.py")
pattern = [25, 26, 27, 28, 29, 31]
n = 31
failures = 0
checked = 0
for line in open("second_lines_31.txt"):
    fields = dict(f.split("=", 1) for f in line.split()[2:] if "=" in f)
    a = int(line.split()[1])
    moduli = [int(x) for x in fields["S"].split(".")]
    ok = first.is_obstacle(n, 74, a, moduli)
    system = first.find_system(n, 75, a)
    ok = ok and system is not None and first.is_system(n, 75, a, system)
    failures += not ok
    checked += 1
print(f"n={n}: program 1 checker on program 2 list: {checked} windows, obstacle at t=74 and system at t=75, failures so far {failures}")
checked = 0
for line in open("first_starts_31.txt"):
    a = int(line)
    ok = second.is_obstacle(n, 74, a, pattern)
    system = second.find_system(n, 75, a)
    ok = ok and system is not None and second.is_system(n, 75, a, system)
    failures += not ok
    checked += 1
print(f"n={n}: program 2 checker on program 1 list: {checked} windows, obstacle at t=74 and system at t=75, failures so far {failures}")
print("TOTAL FAILURES", failures)
