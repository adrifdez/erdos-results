import re

claimed = dict(zip(range(70, 91), [34, 34, 34, 35, 35, 35, 36, 37, 37, 37, 38, 38, 38, 39, 39, 40, 40, 40, 41, 41, 42]))
excluded_pairs = [(70, 33), (73, 34), (76, 35), (77, 36), (80, 37), (83, 38), (85, 39), (88, 40), (90, 41)]
upper = {}
for line in open("../witnesses.txt"):
    if line.strip():
        t = int(re.search(r"t=(\d+)", line).group(1))
        upper[t] = int(re.search(r"ub=(\d+)", line).group(1))
all_ok = True
for t in range(70, 91):
    lower = max([b + 1 for (s, b) in excluded_pairs if s <= t], default=None)
    ok = lower == upper.get(t) == claimed[t]
    all_ok &= ok
    print(f"t={t} lower_from_claims1and3={lower} upper_from_witness={upper.get(t)} claimed={claimed[t]} ok={ok}")
print("CLAIM4_FOLLOWS" if all_ok else "CLAIM4_GAP")
