import argparse
import pathlib
import sys

GOLOMB_LENGTHS = {1: 0, 2: 1, 3: 3, 4: 6, 5: 11, 6: 17, 7: 25, 8: 34, 9: 44, 10: 55, 11: 72, 12: 85, 13: 106}
PUBLISHED_K10_RANGES = [(40, 46, 52), (47, 50, 53), (51, 55, 54), (56, 56, 55)]
PUBLISHED_K10_THRESHOLD_COUNTS = {40: 2, 47: 2, 51: 2, 56: 2}
PUBLISHED_AT_37 = {11: 59, 12: 64, 13: 69}


def full_size(k):
    return k * (k + 1) // 2


def sumset_size(elements):
    return len({a + b for a in elements for b in elements})


class Report:
    def __init__(self):
        self.failures = []

    def fail(self, message):
        self.failures.append(message)
        print(f"FAIL {message}")


def parse_out_file(path, k, report):
    rows = {}
    for line_number, line in enumerate(path.read_text().splitlines(), start=1):
        fields = line.split()
        if not fields:
            continue
        where = f"{path.name}:{line_number}"
        if len(fields) != k + 3:
            report.fail(f"{where}: expected {k + 3} fields, found {len(fields)}")
            continue
        try:
            diameter, claimed, *witness = (int(x) for x in fields[:-1])
        except ValueError:
            report.fail(f"{where}: non-integer field")
            continue
        count = None if fields[-1] == "-" else int(fields[-1])
        if diameter in rows:
            report.fail(f"{where}: diameter {diameter} repeated")
        rows[diameter] = (claimed, witness, count)
    return rows


def check_row(k, diameter, claimed, witness, count, report):
    where = f"k={k} D={diameter}"
    if len(set(witness)) != k or len(witness) != k:
        report.fail(f"{where}: witness does not have {k} distinct elements")
        return
    if min(witness) != 0 or max(witness) != diameter:
        report.fail(f"{where}: witness must contain 0 and D and lie in [0, D]")
    if any(a < 0 or a > diameter for a in witness):
        report.fail(f"{where}: witness leaves [0, D]")
    actual = sumset_size(witness)
    if actual != claimed:
        report.fail(f"{where}: |A+A| of the witness is {actual}, file claims {claimed}")
    if count is not None:
        mirror = sorted(diameter - a for a in witness)
        least = 1 if mirror == sorted(witness) else 2
        if count < least:
            report.fail(f"{where}: count {count} below the {least} sets given by the witness and its mirror")


def build_column(k, rows, report):
    diameters = sorted(rows)
    if not diameters:
        report.fail(f"k={k}: empty file")
        return None
    expected = list(range(k - 1, diameters[-1] + 1))
    if diameters != expected:
        report.fail(f"k={k}: diameters are not contiguous from {k - 1}")
        return None
    column = {}
    best = 0
    for diameter in diameters:
        best = max(best, rows[diameter][0])
        column[diameter + 1] = best
    return column


def thresholds_of(column):
    return {value: min(n for n in column if column[n] >= value) for value in set(column.values())}


def taken_values(column):
    return sorted(set(column.values()))


def least_diameter_by_loss(k, rows):
    result = {}
    for diameter in sorted(rows):
        loss = full_size(k) - rows[diameter][0]
        for allowed in range(loss, full_size(k) + 1):
            result.setdefault(allowed, diameter)
    return result


def validate_published(k, column, rows, report, allow_cut):
    if k in GOLOMB_LENGTHS:
        golomb = GOLOMB_LENGTHS[k]
        last = max(rows)
        if allow_cut and last < golomb and rows[last][0] < full_size(k):
            print(f"SKIP k={k}: column cut at D={last}, saturation not checked")
        elif last != golomb:
            report.fail(f"k={k}: file ends at D={last}, optimal Golomb length is {golomb}")
        elif column.get(golomb + 1) != full_size(k):
            report.fail(f"k={k}: s(k, G+1) != C(k+1,2)")
        elif column.get(golomb, full_size(k)) >= full_size(k):
            report.fail(f"k={k}: s(k, G) already saturated")
        else:
            print(f"PASS k={k}: saturates exactly at n = G(k)+1 = {golomb + 1}")
    if k == 10:
        published = {n: 2 * n - 1 for n in range(10, 22)}
        for low, high, value in PUBLISHED_K10_RANGES:
            published.update({n: value for n in range(low, high + 1)})
        compared = [n for n in published if n in column]
        if all(column[n] == published[n] for n in compared):
            print(f"PASS k=10: column matches the published values at {len(compared)} of {len(published)} n")
        else:
            report.fail("k=10: column differs from the published values")
        counts = {n: rows[n - 1][2] for n in PUBLISHED_K10_THRESHOLD_COUNTS if n - 1 in rows}
        if all(counts[n] == PUBLISHED_K10_THRESHOLD_COUNTS[n] for n in counts):
            print(f"PASS k=10: maximizer counts are 2 at n = {', '.join(map(str, counts))}")
        else:
            report.fail(f"k=10: maximizer counts {counts} differ from the published ones")
    if k in PUBLISHED_AT_37 and 37 in column:
        if column[37] == PUBLISHED_AT_37[k]:
            print(f"PASS k={k}: s({k},37) = {PUBLISHED_AT_37[k]}")
        else:
            report.fail(f"k={k}: s({k},37) = {column.get(37)}, published {PUBLISHED_AT_37[k]}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("out_directory")
    parser.add_argument("--k", type=int, nargs="*", default=None)
    parser.add_argument("--validate", action="store_true")
    parser.add_argument("--quiet", action="store_true")
    parser.add_argument("--allow-cut", action="store_true")
    arguments = parser.parse_args()
    out_directory = pathlib.Path(arguments.out_directory)
    if arguments.k:
        ks = arguments.k
    else:
        ks = sorted(int(p.stem[1:]) for p in out_directory.glob("k*.txt") if p.stem[1:].isdigit())
    report = Report()
    for k in ks:
        path = out_directory / f"k{k}.txt"
        if not path.exists():
            report.fail(f"missing {path}")
            continue
        rows = parse_out_file(path, k, report)
        for diameter, (claimed, witness, count) in sorted(rows.items()):
            check_row(k, diameter, claimed, witness, count, report)
        column = build_column(k, rows, report)
        if column is None:
            continue
        print(f"k={k}: {len(rows)} witnesses checked, D = {min(rows)}..{max(rows)}")
        if not arguments.quiet:
            print(f"k={k} column s(k,n), n = {min(column)}..{max(column)}:")
            print("  " + " ".join(f"{n}:{column[n]}" for n in sorted(column)))
            thresholds = thresholds_of(column)
            print(f"k={k} thresholds (value taken -> least n, maximizers with diameter n-1):")
            for value in taken_values(column):
                n = thresholds[value]
                count = rows[n - 1][2]
                print(f"  {value} -> {n}  count={count if count is not None else '-'}")
            by_loss = least_diameter_by_loss(k, rows)
            print(f"k={k} least diameter by loss L (|A+A| >= C(k+1,2) - L):")
            print("  " + " ".join(f"L{loss}:{by_loss[loss]}" for loss in range(0, 7) if loss in by_loss))
        if arguments.validate:
            validate_published(k, column, rows, report, arguments.allow_cut)
    if report.failures:
        print(f"RESULT FAIL ({len(report.failures)} failures)")
        sys.exit(1)
    print("RESULT PASS")


if __name__ == "__main__":
    main()
