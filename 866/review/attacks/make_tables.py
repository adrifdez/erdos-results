import re
import sys
from pathlib import Path

rows, folder = Path(sys.argv[1]), Path(sys.argv[2])
folder.mkdir(exist_ok=True)
entries = {}
for line in rows.read_text().splitlines():
    terms, blocks, omitted, value = map(int, re.match(r"k=(\d+) N=(\d+) r=(\d+) g=(\d+)", line).groups())
    removed = {int(word) for word in line.split("removed")[1].split()}
    mask = sum(1 << item for item in range(1, 2 * blocks + 1) if item not in removed)
    entries[terms, blocks] = f"{terms} {blocks} {2 * blocks - omitted} {value} {mask} 0 0"
for terms in range(6, 11):
    (folder / f"k{terms}.txt").write_text("".join(entries[terms, blocks] + "\n" for blocks in range(1, 23)))
