# Independent verifier for a periodic tile strategy on the (7, inf, 7) strip.
import re, sys, itertools, subprocess
txt = open(sys.argv[1]).read().split("M=8")[0]
M, W = 7, 4
cell = {}   # (rx,y) -> (tile, shift, id)
for y, row in re.findall(r"y=(\d+): (.*)", txt):
    for rx, (t, sh, i) in enumerate(re.findall(r"T(\d+)\(sh=(-?\d+),id=(\d+)\)", row)):
        cell[(rx, int(y))] = (int(t), int(sh), int(i))
clauses = {int(t): [int(v) for v in c.split()] for t, c in re.findall(r"Tile (\d+) clauses \(\d+\):(.*)", txt)}
def owner(x, y):  # -> (tile, copy index, local id)
    rx = x % W; t, sh, i = cell[(rx, y)]
    return t, (x - rx) // W - sh, i
# 1) partition check: every tile copy has exactly 14 distinct cells, ids 0..13
copies = {}
for x in range(-60, 60):
    for y in range(M):
        copies.setdefault(owner(x, y)[:2], []).append(owner(x, y)[2])
inner = [k for k in copies if -10 <= k[1] <= 10]
assert all(sorted(copies[k]) == list(range(14)) for k in inner), "not a partition"
# 2) every 7-line in a big window contains some clause of the tile copy it meets
dirs = [(1,0),(0,1),(1,1),(1,-1)]
nlines = 0
for x0 in range(-30, 30):
    for y0 in range(M):
        for dx, dy in dirs:
            pts = [(x0+t*dx, y0+t*dy) for t in range(7)]
            if not all(0 <= y < M for _, y in pts): continue
            nlines += 1
            traces = {}
            for x, y in pts:
                t, c, i = owner(x, y); traces[(t, c)] = traces.get((t, c), 0) | (1 << i)
            ok = any((cl & m) == cl for (t, c), m in traces.items() for cl in clauses[t])
            assert ok, ("uncovered line", pts)
print("partition OK; lines checked:", nlines, "all covered by a clause")
for t in sorted(clauses):
    r = subprocess.run(["./mb", str(14)] + [str(c) for c in clauses[t]], capture_output=True, text=True)
    print("tile", t, "local Maker-Breaker (Maker first):", r.stdout.strip())
