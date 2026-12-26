#!/usr/bin/env python3
"""Merge PARTIAL BCERT_V1 certificates (each solving some root Maker moves, made with ROOT=... ./bcert) into one
certificate. Untrusted glue: the merged file must still pass check_bcert.py, which demands every root move.
Usage: merge_bcert.py out.cert part1.cert part2.cert ..."""
import sys
out, parts = sys.argv[1], sys.argv[2:]
game = n = None; body = []; root = []
for p in parts:
    with open(p) as f:
        assert f.readline().startswith("BCERT_V1")
        g = f.readline().split()[1]; m = int(f.readline().split()[1]); k = int(f.readline().split()[1])
        assert game in (None, g) and n in (None, m); game, n = g, m
        nodes = [f.readline().split() for _ in range(k)]
    off = 1 + len(body)            # node i of this part -> off + i; part roots are folded into new node 0
    def fix(i): return off + i
    for nd in nodes:
        if nd[0] == "M":
            v = nd[2:]
            nd = ["M", nd[1]] + [x if j % 3 < 2 else str(fix(int(x))) for j, x in enumerate(v)]
        elif nd[0] == "S":
            nd = ["S", nd[1]] + [str(fix(int(x))) for x in nd[2:]]
        body.append(nd)
    r = body[off - 1]; assert r[0] == "M"
    root += r[2:]
with open(out, "w") as f:
    f.write("BCERT_V1\nGAME %s\nN %d\nNODES %d\n" % (game, n, len(body) + 1))
    f.write("M %d %s\n" % (len(root) // 3, " ".join(root)))
    for nd in body:
        f.write(" ".join(nd) + "\n")
print("merged %d parts: %d nodes, %d root moves" % (len(parts), len(body) + 1, len(root) // 3))
