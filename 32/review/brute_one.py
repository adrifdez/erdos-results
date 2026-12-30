import sys

from brute_small import covers_exist

k = int(sys.argv[1])
m = int(sys.argv[2])
for limit in (m, m + 1):
    found, nodes = covers_exist(limit, k)
    print(f"k={k} N={limit} cover={found} nodes={nodes}", flush=True)
