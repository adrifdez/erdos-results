import sys

def main(src, dst):
    rows = []
    for line in open(src):
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        k_text, n_text, set_text = line.split()
        rows.append((int(k_text), int(n_text), [int(v) for v in set_text.split(",")]))
    out = []
    for k, n, elements in rows:
        out.append(("drop_largest", k, n, elements[:-1]))
        out.append(("drop_smallest_nonzero", k, n, [elements[0]] + elements[2:]))
        out.append(("shift_largest_up", k, n, elements[:-1] + [elements[-1] + 1]))
        out.append(("shift_middle_down", k, n, elements[: len(elements) // 2] + [elements[len(elements) // 2] - 1] + elements[len(elements) // 2 + 1:]))
        out.append(("extend_n_by_one", k, n + 1, elements))
        out.append(("size_limit_minus_one", k - 1, n, elements))
        out.append(("out_of_range_element", k, n, elements[:-1] + [n + 3]))
        out.append(("duplicate_instead_of_largest", k, n, elements[:-1] + [elements[0]]))
    with open(dst, "w") as f:
        for name, k, n, elements in out:
            f.write(f"# {name}\n{k} {n} {','.join(map(str, elements))}\n")

if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
