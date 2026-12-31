import glob
import os
import sys


def read_main(path):
    info, levels = {}, None
    with open(path) as handle:
        for line in handle:
            if line.startswith("RESULT"):
                info = dict(field.split("=", 1) for field in line.split()[1:])
            elif line.startswith("DEPTHS"):
                levels = [int(x) for x in line.split()[1:]]
    return info, levels


def read_simple(path):
    info, levels = {}, None
    with open(path) as handle:
        for line in handle:
            if line.startswith("SIMPLE"):
                info = dict(field.split("=", 1) for field in line.split()[1:])
            elif line.startswith("LEVELS"):
                levels = [int(x) for x in line.split()[1:]]
    return info, levels


def main():
    main_folder, simple_folder, split = sys.argv[1], sys.argv[2], int(sys.argv[3])
    compared = matched = 0
    main_nodes = simple_nodes = 0
    for path in sorted(glob.glob(os.path.join(simple_folder, "part_*.out"))):
        name = os.path.basename(path)
        s_info, s_levels = read_simple(path)
        m_info, m_levels = read_main(os.path.join(main_folder, name))
        if not s_info or not m_info or m_info.get("complete") != "1":
            print("MISSING", name)
            continue
        if s_info["keysplit"] != "1" or m_info["keysplit"] != "1" or s_info["parts"] != m_info["parts"] or s_info["part"] != m_info["part"]:
            print("MISMATCHED_SETTINGS", name)
            continue
        compared += 1
        below_main = m_levels[split:]
        below_simple = s_levels[split:]
        same = below_main == below_simple and m_levels[:split] == s_levels[:split] and s_info["solutions"] == m_info["solutions"]
        matched += same
        main_nodes += sum(below_main)
        simple_nodes += sum(below_simple)
        print("PART", name, "MATCH" if same else "DIFFER", "nodes_below_split", sum(below_main), sum(below_simple), "solutions", m_info["solutions"], s_info["solutions"])
    print("COMPARED", compared, "MATCHED", matched, "main_nodes_below_split", main_nodes, "simple_nodes_below_split", simple_nodes)
    print("ALL_COMPARED_PARTS_MATCH", compared > 0 and compared == matched)


if __name__ == "__main__":
    main()
