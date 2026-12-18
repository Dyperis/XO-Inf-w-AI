import sys
from collections import Counter
def lines_traces(n, s, H=4, K=7):
    def blk(x, y):
        by = y // H; x2 = x - by*s; bx = x2 // n
        return (bx, by), (y - by*H, x2 - bx*n)
    out = set()
    for r in range(H):
        for c in range(n):
            for dx, dy in [(1,0),(0,1),(1,1),(1,-1)]:
                for off in range(K):
                    pts = [(c+(t-off)*dx, r+(t-off)*dy) for t in range(K)]
                    tr = {}
                    for x, y in pts:
                        b, loc = blk(x, y); tr.setdefault(b, set()).add(loc)
                    out.add(frozenset(frozenset(v) for v in tr.values() if len(v) >= 2))
    return list(out)
def family(n, s, H=4):
    global _H; _H=H
    L = lines_traces(n, s, H)
    T = set()
    # lines with a single option first, then by max option size descending
    L.sort(key=lambda opts: (len(opts), -max(len(o) for o in opts)))
    for _ in range(3):
        for opts in L:
            if any(any(t <= o for t in T) for o in opts): continue
            best = max(len(o) for o in opts)
            cand = [o for o in opts if len(o) == best]
            # tie-break: the option sharing most cells with existing targets (keeps targets clustered)
            cand.sort(key=lambda o: (-sum(len(o & t) for t in T), sorted(o)))
            T.add(cand[0])
        T = {t for t in T if not any(u < t for u in T)}
    # final validity: every line has an option containing a target
    assert all(any(any(t <= o for t in T) for o in opts) for opts in L)
    return sorted(T, key=lambda t: (len(t), sorted(t)))
if __name__ == '__main__':
    for n in map(int, sys.argv[1].split(',')):
        for s in range(0, n):
            F = family(n, s); print(n, s, len(F), dict(sorted(Counter(len(t) for t in F).items())))
