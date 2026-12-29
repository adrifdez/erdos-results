import collections
import json
import sys

for path in sys.argv[1:]:
    counts = collections.Counter()
    seconds = collections.defaultdict(float)
    longest = collections.defaultdict(float)
    cases = None
    final = None
    for line in open(path):
        record = json.loads(line)
        if "header" in record:
            cases = record["cases"]
        elif "summary" in record:
            final = record
        else:
            key = (record["delta"], "H" if record["H"] else "free", record["status"], record["verified"])
            counts[key] += 1
            seconds[record["delta"]] += record["seconds"]
            longest[record["delta"]] = max(longest[record["delta"]], record["seconds"])
    print(path, "cases", cases, "done", sum(counts.values()), "final" if final else "running")
    for key in sorted(counts):
        print("  delta=%d mode=%s %s verified=%s count=%d" % (key + (counts[key],)))
    for delta in sorted(seconds):
        print("  delta=%d cpu_seconds=%.0f longest=%.1f" % (delta, seconds[delta], longest[delta]))
    if final:
        print("  wall_seconds", final["wall_seconds"], "summary", final["summary"])
