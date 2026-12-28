import argparse
import sys
import time


def exhaustive_cell(marks, diameter):
    best_size = -1
    best_count = 0
    best_witness = None
    final_bit = 1 << (2 * diameter)

    def extend(next_start, elements_mask, sums_mask, chosen):
        nonlocal best_size, best_count, best_witness
        missing = marks - 2 - len(chosen)
        if missing == 0:
            size = (sums_mask | (elements_mask << diameter) | final_bit).bit_count()
            if size > best_size:
                best_size, best_count, best_witness = size, 1, [0] + chosen + [diameter]
            elif size == best_size:
                best_count += 1
            return
        for element in range(next_start, diameter - missing + 1):
            extend(
                element + 1,
                elements_mask | (1 << element),
                sums_mask | (elements_mask << element) | (1 << (2 * element)),
                chosen + [element],
            )

    if marks == 1:
        raise ValueError("marks must be at least 2")
    extend(1, 1, 1, [])
    return best_size, best_witness, best_count


def format_line(diameter, size, witness, count):
    return f"{diameter} {size} witness {' '.join(map(str, witness))} {count}"


def parse_cells(text):
    cells = []
    for chunk in text.split(","):
        marks_text, span = chunk.split(":")
        first, last = span.split("-")
        marks = int(marks_text)
        for diameter in range(max(int(first), marks - 1), int(last) + 1):
            cells.append((marks, diameter))
    return cells


def read_program_rows(folder, marks):
    rows = {}
    try:
        with open(f"{folder}/k{marks}.txt") as stream:
            for line in stream:
                fields = line.split()
                if fields:
                    rows[int(fields[0])] = line.strip()
    except FileNotFoundError:
        pass
    return rows


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--cells", required=True)
    parser.add_argument("--compare-dir")
    args = parser.parse_args()
    cache = {}
    mismatches = 0
    missing = 0
    compared = 0
    for marks, diameter in parse_cells(args.cells):
        started = time.time()
        size, witness, count = exhaustive_cell(marks, diameter)
        elapsed = time.time() - started
        expected = format_line(diameter, size, witness, count)
        status = ""
        if args.compare_dir:
            if marks not in cache:
                cache[marks] = read_program_rows(args.compare_dir, marks)
            program_line = cache[marks].get(diameter)
            if program_line is None:
                status = "MISSING"
                missing += 1
            elif program_line == expected:
                status = "OK"
                compared += 1
            else:
                status = f"MISMATCH program={program_line}"
                mismatches += 1
        print(f"k={marks} {expected} {status} {elapsed:.2f}s", flush=True)
    if args.compare_dir:
        print(f"summary compared_ok={compared} mismatches={mismatches} missing={missing}", flush=True)
        if mismatches or missing:
            sys.exit(1)


if __name__ == "__main__":
    main()
