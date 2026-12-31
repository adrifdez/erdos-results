import re
import subprocess
import sys
import time

from parts import BINARY


def main():
    mark_count = int(sys.argv[1])
    bound_text = sys.argv[2]
    mode = sys.argv[3]
    part_total = int(sys.argv[4])
    prefix_depth = int(sys.argv[5])
    sampled_parts = [int(value) for value in sys.argv[6].split(",")]
    started = time.monotonic()
    processes = [subprocess.Popen(["nice", "-n", "19", BINARY, str(mark_count), bound_text, mode,
                                   "-p", f"{part}/{part_total}", "-d", str(prefix_depth)],
                                  stdout=subprocess.PIPE, text=True)
                 for part in sampled_parts]
    outputs = [process.communicate()[0] for process in processes]
    nodes = [int(re.search(r"nodes=(\d+)", output).group(1)) for output in outputs]
    seconds = [float(re.search(r"seconds=([\d.]+)", output).group(1)) for output in outputs]
    prefixes = re.search(r"prefixes=(\d+)", outputs[0]).group(1)
    verdicts = [re.search(r"verdict=(\w+)", output).group(1) for output in outputs]
    scale = part_total / len(sampled_parts)
    rate = sum(nodes) / max(sum(seconds), 1e-9)
    print(f"SAMPLE n={mark_count} V={bound_text} mode={mode} parts={len(sampled_parts)}/{part_total} depth={prefix_depth} "
          f"prefixes={prefixes} verdicts={','.join(sorted(set(verdicts)))} sampled_nodes={sum(nodes)} "
          f"estimated_nodes={sum(nodes) * scale:.3e} estimated_cpu_seconds={sum(seconds) * scale:.0f} "
          f"nodes_per_cpu_second={rate:.3e} part_nodes_min={min(nodes)} part_nodes_max={max(nodes)} "
          f"wall={time.monotonic() - started:.1f}", flush=True)


if __name__ == "__main__":
    main()
