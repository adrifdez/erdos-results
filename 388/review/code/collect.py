import os
import sys
import json


def main():
    root = sys.argv[1]
    rows = []
    for name in sorted(os.listdir(os.path.join(root, "runs")), key=lambda s: int("".join(ch for ch in s if ch.isdigit()) or 0)):
        path = os.path.join(root, "runs", name, "summary.json")
        if not os.path.exists(path):
            continue
        s = json.load(open(path))
        prm = json.load(open(os.path.join(root, "runs", name, "params.json")))
        r = [name, s["k"], s["x1"], s["X1"], prm["e"], prm["r0"], prm["all_certified"]]
        r.append(s.get("sieve1", {}).get("survivors", "-"))
        r.append(s.get("sieve2", {}).get("survivors", "-"))
        r.append(s.get("lloop1", {}).get("tested", s.get("window", "-")[:5] if "window" in s else "-"))
        r.append(s.get("lloop1", {}).get("hits", "-"))
        r.append(s.get("lloop1_equals_lloop2", "-"))
        u = s.get("unrestricted", {})
        r.append(u.get("tested", "-"))
        r.append("%s/%s/%s" % (u.get("hits_all", "-"), u.get("hits_odd_X", "-"), u.get("hits_in_class", "-")) if u else "-")
        r.append(s.get("total_seconds", "-"))
        rows.append(r)
    head = ["run", "k", "x1", "X1", "e", "r0", "cert", "s1_surv", "s2_surv", "l_tested", "l_hits", "L1==L2", "U_tested", "U_hits all/odd/class", "secs"]
    print("| " + " | ".join(head) + " |")
    print("|" + "---|" * len(head))
    for r in rows:
        print("| " + " | ".join(str(v) for v in r) + " |")


if __name__ == "__main__":
    main()
