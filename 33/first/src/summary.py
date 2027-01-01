#!/usr/bin/env python3
import os
import sys
from math import isqrt


def parse_list(s):
    if s == "-":
        return []
    return [int(x) for x in s.split(",")]


def parse_record(line):
    parts = line.split(" ")
    values = {}
    for p in parts[1:]:
        key, sep, val = p.partition("=")
        if not sep or key in values:
            raise ValueError(f"malformed field {p!r}")
        values[key] = val
    return parts[0], values


class Space:
    def __init__(self, n):
        self.n = n
        self.full = (1 << (n + 1)) - 1
        self.cov = []
        for d in range(n + 1):
            mask = 0
            j = 0
            while d + j * j <= n:
                mask |= 1 << (d + j * j)
                j += 1
            self.cov.append(mask)

    def uncovered(self, elements):
        u = self.full
        for d in elements:
            u &= ~self.cov[d]
        return u

    def shifts_covering(self, x):
        return [x - m * m for m in range(isqrt(x) + 1)]


def cover_problem(space, k, elements):
    n = space.n
    if len(elements) > k:
        return "more than k elements"
    if len(set(elements)) != len(elements):
        return "repeated element"
    if any(d < 0 or d > n for d in elements):
        return "element outside [0,N]"
    covered = [False] * (n + 1)
    for d in elements:
        j = 0
        while d + j * j <= n:
            covered[d + j * j] = True
            j += 1
    for x in range(n + 1):
        if not covered[x]:
            return f"point {x} uncovered"
    return None


def popcount(x):
    return bin(x).count("1")


class Invalid(Exception):
    pass


def require(cond, msg):
    if not cond:
        raise Invalid(msg)


def check_closed(space, k, elements, forbidden, rec):
    u = space.uncovered(elements)
    r = k - len(elements)
    reason = rec.get("reason")
    allowed = [d for d in range(space.n + 1) if d not in forbidden]
    if reason == "budget":
        require(r <= 0 and u != 0, "budget leaf not justified")
    elif reason == "nocand":
        x = int(rec["point"])
        require(0 <= x <= space.n and (u >> x) & 1, "nocand point not uncovered")
        require(all(d in forbidden for d in space.shifts_covering(x)), "nocand point has an allowed shift")
    elif reason == "capacity":
        counts = sorted((popcount(space.cov[d] & u) for d in allowed), reverse=True)
        require(r >= 0 and sum(counts[:r]) < popcount(u), "capacity leaf not justified")
    elif reason == "lp":
        scale = int(rec["scale"])
        require(scale >= 1, "lp scale must be positive")
        weights = {}
        if rec["weights"] != "-":
            for item in rec["weights"].split(","):
                a, _, b = item.partition(":")
                x, y = int(a), int(b)
                require(0 <= x <= space.n and (u >> x) & 1, "lp weight on a covered point")
                require(y >= 0 and x not in weights, "lp weight invalid")
                weights[x] = y
        for d in allowed:
            load = 0
            j = 0
            while d + j * j <= space.n:
                load += weights.get(d + j * j, 0)
                j += 1
            require(load <= scale, f"lp constraint of shift {d} violated")
        require(sum(weights.values()) > r * scale, "lp leaf not justified")
    else:
        raise Invalid(f"unknown reason {reason}")


def summarize(manifest, piecedir):
    mf = open(manifest)
    header = mf.readline().rstrip("\n")
    require(header.startswith("MANIFEST "), "missing header")
    _, head = parse_record(header)
    n, k, depth = int(head["N"]), int(head["K"]), int(head["depth"])
    space = Space(n)
    end = None
    nrecords = 0
    stack = []
    counts = {"INTERNAL": 0, "CLOSED": 0, "PIECE": 0, "COVER": 0}
    next_piece = 0
    missing = 0
    done = 0
    piece_nodes = 0
    piece_seconds = 0.0
    max_piece = 0
    covers = []
    first = True
    for raw in mf:
        line = raw.rstrip("\n")
        require(end is None, "record after END")
        if line.startswith("END "):
            _, end = parse_record(line)
            continue
        nrecords += 1
        kind, rec = parse_record(line)
        require(kind in counts, f"unknown record {kind}")
        counts[kind] += 1
        path = rec["path"]
        elements = parse_list(rec["D"])
        forbidden_list = parse_list(rec["F"])
        forbidden = set(forbidden_list)
        require(forbidden_list == sorted(forbidden), "F not sorted and distinct")
        require(all(0 <= d <= n for d in elements + forbidden_list), "value outside [0,N]")
        if first:
            require(path == "r" and elements == [] and forbidden_list == [], "root record wrong")
            first = False
        else:
            require(stack, f"record {path} after the tree is complete")
            parent = stack[-1]
            i = parent["next"]
            require(path == parent["path"] + "." + str(i), f"expected child {parent['path']}.{i}, got {path}")
            exp_d = parent["D"] + [parent["keep"][i]]
            exp_f = sorted(set(parent["F"]) | set(parent["dom"]) | set(parent["keep"][:i]))
            require(elements == exp_d, f"D of {path} does not follow from its parent")
            require(forbidden_list == exp_f, f"F of {path} does not follow from its parent")
            parent["next"] += 1
        require(len(set(elements)) == len(elements), "repeated element in D")
        require(not (set(elements) & forbidden), "D meets F")
        if kind == "PIECE":
            require(len(elements) == depth, f"piece {path} at wrong depth")
            pid = int(rec["id"])
            require(pid == next_piece, "piece ids not consecutive")
            next_piece += 1
            fn = os.path.join(piecedir, f"p{pid}.txt")
            if not os.path.exists(fn):
                missing += 1
            else:
                with open(fn) as fh:
                    res_lines = [x for x in fh.read().split("\n") if x]
                require(len(res_lines) == 1, f"piece file {fn} malformed")
                rkind, res = parse_record(res_lines[0])
                require(rkind == "PIECE", f"piece file {fn} malformed")
                require(int(res["id"]) == pid and int(res["N"]) == n and int(res["K"]) == k, f"{fn} header mismatch")
                require(res["path"] == path and res["D"] == rec["D"] and res["F"] == rec["F"], f"{fn} piece mismatch")
                nodes = int(res["nodes"])
                require(nodes >= 1, f"{fn} node count")
                piece_nodes += nodes
                max_piece = max(max_piece, nodes)
                piece_seconds += float(res["seconds"])
                done += 1
                if res["status"] == "COVERS":
                    cov = parse_list(res["cover"])
                    problem = cover_problem(space, k, cov)
                    require(problem is None, f"reported cover in {fn} fails: {problem}")
                    covers.append(cov)
                else:
                    require(res["status"] == "INFEASIBLE", f"{fn} unknown status")
        else:
            require(len(elements) < depth, f"{kind} record {path} at depth >= split depth")
            if kind == "COVER":
                problem = cover_problem(space, k, elements)
                require(problem is None, f"top-level cover fails: {problem}")
                covers.append(elements)
            elif kind == "CLOSED":
                check_closed(space, k, elements, forbidden, rec)
            else:
                u = space.uncovered(elements)
                require(u != 0 and len(elements) < k, f"internal node {path} should be a leaf")
                x = int(rec["point"])
                require(0 <= x <= n and (u >> x) & 1, f"branch point of {path} is covered")
                keep = parse_list(rec["keep"])
                dom = parse_list(rec["dom"])
                allowed = [d for d in space.shifts_covering(x) if d not in forbidden]
                require(len(set(keep + dom)) == len(keep) + len(dom), f"{path}: keep/dom overlap")
                require(sorted(keep + dom) == sorted(allowed), f"{path}: candidates of point {x} incomplete")
                for dd in dom:
                    cu = space.cov[dd] & u
                    require(any(cu & ~(space.cov[c] & u) == 0 for c in keep), f"{path}: {dd} not dominated")
                node = {"path": path, "D": elements, "F": forbidden_list, "keep": keep, "dom": dom, "next": 0}
                stack.append(node)
        while stack and stack[-1]["next"] == len(stack[-1]["keep"]):
            stack.pop()
        if covers:
            break
    mf.close()
    top = counts["INTERNAL"] + counts["CLOSED"] + counts["COVER"]
    if not covers:
        require(end is not None, "missing END line")
        require(not first, "empty manifest")
        require(not stack, "tree incomplete: some children missing")
        require(int(end["pieces"]) == next_piece, "piece count mismatch")
        require(int(end["records"]) == nrecords, "record count mismatch")
        require(int(end["topnodes"]) == top, "top node count mismatch")
    total = top + piece_nodes
    print(f"# manifest N={n} K={k} depth={depth} records={nrecords} internal={counts['INTERNAL']} "
          f"closed={counts['CLOSED']} pieces={next_piece}")
    print(f"# pieces done={done} missing={missing} piece_nodes={piece_nodes} max_piece_nodes={max_piece} "
          f"cpu_seconds={piece_seconds:.1f}")
    if covers:
        c = sorted(covers[0])
        return f"RESULT k={k} N={n} COVERS {','.join(map(str, c))}"
    if missing:
        return f"RESULT k={k} N={n} INCOMPLETE missing={missing} of {next_piece}"
    return f"RESULT k={k} N={n} INFEASIBLE nodes={total}"


def main():
    if len(sys.argv) == 5 and sys.argv[1] == "check":
        n, k = int(sys.argv[2]), int(sys.argv[3])
        problem = cover_problem(Space(n), k, parse_list(sys.argv[4]))
        if problem is None:
            print(f"CHECK OK k={k} N={n}")
            return 0
        print(f"CHECK FAIL k={k} N={n} {problem}")
        return 1
    if len(sys.argv) != 3:
        print("usage: summary.py MANIFEST PIECEDIR | summary.py check N K LIST", file=sys.stderr)
        return 2
    try:
        line = summarize(sys.argv[1], sys.argv[2])
    except (Invalid, ValueError, KeyError, OSError) as exc:
        print(f"RESULT INVALID {exc}")
        return 1
    print(line)
    return 0 if " INFEASIBLE " in line or " COVERS " in line else 1


if __name__ == "__main__":
    sys.exit(main())
