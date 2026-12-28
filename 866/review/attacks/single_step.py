import sys
from pathlib import Path

source = Path(sys.argv[1]).read_text()
check = {}
exec(compile(source[: source.rindex("\nmain()")], "check", "exec"), check)
folder, terms, tools, wanted = Path(sys.argv[2]), int(sys.argv[3]), sys.argv[4], int(sys.argv[5])
chain = check["read_chain"](folder)
assumed = {blocks: budget + 1 for budget, blocks, _ in chain if budget < wanted}
budget, blocks, path = chain[wanted]
lemmas = {size: minimum for size, minimum in assumed.items() if size < blocks}
verdict, size = check["refute"](check["cnf"](blocks, budget, check["read_tuples"](path, terms, blocks), lemmas), tools)
print(f"k={terms} N={blocks} omits more than {budget}: {verdict}, proof bytes {size}, assuming steps {sorted(lemmas.items())}")
