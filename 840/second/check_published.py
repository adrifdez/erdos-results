import sys

GOLOMB_LENGTH = {10: 55, 11: 72, 12: 85, 13: 106}
VALUES_AT_37 = {11: 59, 12: 64, 13: 69}
PUBLISHED_K10_RANGES = [(40, 46, 52), (47, 50, 53), (51, 55, 54)]
PUBLISHED_K10_THRESHOLDS = {40: 2, 47: 2, 51: 2, 56: 2}


def sumset_size(elements):
    return len({a + b for index, a in enumerate(elements) for b in elements[index:]})


def load_rows(folder, marks):
    rows = {}
    with open(f"{folder}/k{marks}.txt") as stream:
        for line in stream:
            fields = line.split()
            if not fields:
                continue
            if fields[2] != "witness" or len(fields) != marks + 4:
                raise ValueError(f"k={marks}: malformed line {line.strip()}")
            diameter, size = int(fields[0]), int(fields[1])
            witness = [int(value) for value in fields[3 : 3 + marks]]
            count = fields[-1]
            rows[diameter] = (size, witness, count)
    return rows


def main():
    folder = sys.argv[1] if len(sys.argv) > 1 else "out"
    last_marks = int(sys.argv[2]) if len(sys.argv) > 2 else 13
    failures = []
    for marks, golomb in GOLOMB_LENGTH.items():
        if marks > last_marks:
            continue
        total = marks * (marks + 1) // 2
        try:
            rows = load_rows(folder, marks)
        except (OSError, ValueError) as error:
            failures.append(str(error))
            continue
        expected_diameters = list(range(marks - 1, golomb + 1))
        if sorted(rows) != expected_diameters:
            failures.append(f"k={marks}: diameters present {min(rows)}..{max(rows)} ({len(rows)} rows)")
            continue
        column = {}
        running = 0
        for diameter in expected_diameters:
            size, witness, count = rows[diameter]
            if (
                len(set(witness)) != marks
                or witness != sorted(witness)
                or witness[0] != 0
                or witness[-1] != diameter
                or sumset_size(witness) != size
            ):
                failures.append(f"k={marks} D={diameter}: witness does not give g")
            if count == "-" or int(count) < 1:
                failures.append(f"k={marks} D={diameter}: missing count")
            running = max(running, size)
            column[diameter + 1] = running
        if column[golomb + 1] != total or column[golomb] >= total:
            failures.append(f"k={marks}: saturation not exactly at n=G(k)+1={golomb + 1}")
        if marks in VALUES_AT_37 and column[37] != VALUES_AT_37[marks]:
            failures.append(f"k={marks}: s(k,37)={column[37]} expected {VALUES_AT_37[marks]}")
        if marks == 10:
            for n in range(10, 22):
                if column[n] != 2 * n - 1:
                    failures.append(f"k=10: s(10,{n})={column[n]} expected {2 * n - 1}")
            for first, last, value in PUBLISHED_K10_RANGES:
                for n in range(first, last + 1):
                    if column[n] != value:
                        failures.append(f"k=10: s(10,{n})={column[n]} expected {value}")
            if column[39] >= 52:
                failures.append("k=10: s(10,39) should be below 52")
            for n, expected_count in PUBLISHED_K10_THRESHOLDS.items():
                if column[n] <= column[n - 1]:
                    failures.append(f"k=10: n={n} is not a threshold")
                elif int(rows[n - 1][2]) != expected_count:
                    failures.append(f"k=10: {rows[n - 1][2]} maximizers at n={n}, expected {expected_count}")
        thresholds = []
        previous = 0
        for n in range(marks, golomb + 2):
            if column[n] > previous:
                thresholds.append(f"{column[n]}->{n}({rows[n - 1][2]})")
                previous = column[n]
        print(f"k={marks} thresholds value->least n(maximizers): {' '.join(thresholds)}")
    if failures:
        print("FAILED")
        for failure in failures:
            print(failure)
        sys.exit(1)
    print("all published values, saturation points and witnesses check out")


if __name__ == "__main__":
    main()
