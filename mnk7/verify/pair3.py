# Independent search: periodic pure domino pairing for 3-direction (H,V,D1) k-in-a-row.
import sys
K = int(sys.argv[1]); DMAX = int(sys.argv[2])
D = [(1,0),(0,1),(1,1)]
def lattices(det):
    for c in range(1, det+1):
        if det % c: continue
        a = det // c
        for b in range(a): yield a, b, c
def solve(a, b, c):
    def red(x, y):
        q = y // c; x -= q*b; y -= q*c; return (x % a, y)
    cells = [(x, y) for y in range(c) for x in range(a)]
    idx = {p: i for i, p in enumerate(cells)}
    n = len(cells)
    # windows: (dir, start) -> list of candidate dominoes (as (cell, dir)) fully inside
    wins = []
    for di, (dx, dy) in enumerate(D):
        for (x, y) in cells:
            wins.append([idx[red(x+t*dx, y+t*dy)] for t in range(K-1)] and
                        [(idx[red(x+t*dx, y+t*dy)], di) for t in range(K-1)])
    mate = [-1]*n
    dom = set()
    def partner(i, di, s):
        x, y = cells[i]; dx, dy = D[di]; return idx[red(x+s*dx, y+s*dy)]
    def covered_ok():
        return all(any(d in dom for d in w) for w in wins)
    sys.setrecursionlimit(10000)
    def bt():
        try: i = mate.index(-1)
        except ValueError: return covered_ok()
        for di in range(3):
            for s in (1, -1):
                j = partner(i, di, s)
                if j == i or mate[j] != -1: continue
                base = i if s == 1 else j
                mate[i] = j; mate[j] = i; dom.add((base, di))
                # prune: any window whose candidate set is now impossible? (cheap check skipped)
                if bt(): return True
                mate[i] = mate[j] = -1; dom.discard((base, di))
        return False
    return dom if bt() else None
for det in range(2, DMAX+1, 2):
    for a, b, c in lattices(det):
        r = solve(a, b, c)
        if r:
            print("FOUND det", det, "lattice <(%d,0),(%d,%d)>" % (a, b, c), sorted(r)); sys.exit()
    print("det", det, ": none", flush=True)
