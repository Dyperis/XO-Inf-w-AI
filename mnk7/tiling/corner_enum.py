# Exhaustive: for every way of assigning each low line (max piece <= 3) to one of its 3-cell pieces,
# solve the Maker-Breaker game (Maker first) on the resulting family of triples, split into components.
# If Maker wins every assignment, no line-to-piece assignment of that tiling can make Breaker win.
import sys, itertools
from collections import Counter
from corners import low_lines, mb
def comps(T):
    T = list(T); seen = [False]*len(T); out = []
    for i in range(len(T)):
        if seen[i]: continue
        st = [i]; seen[i] = True; cur = []
        while st:
            j = st.pop(); cur.append(T[j])
            for k in range(len(T)):
                if not seen[k] and T[k] & T[j]: seen[k] = True; st.append(k)
        out.append(frozenset(cur))
    return out
def canon(comp):  # translate to origin (rough canonical form for caching)
    cells = set().union(*comp); r0 = min(r for r, c in cells); c0 = min(c for r, c in cells)
    return frozenset(frozenset((r-r0, c-c0) for r, c in t) for t in comp)
cache = {}
def solve_family(T, lim):
    T = {t for t in T if not any(u < t for u in T)}
    res = 'BREAKER'
    for C in comps(T):
        k = canon(C)
        if k not in cache: cache[k] = mb(list(C), lim)
        if cache[k] == 'MAKER': return 'MAKER'
        if cache[k] != 'BREAKER': res = 'UNKNOWN'
    return res
if __name__ == '__main__':
    H, n, s, lim = map(int, sys.argv[1:5]); allow_pairs = len(sys.argv) > 5
    L = low_lines(H, n, s)
    choices = [[frozenset(o) for o in opts if len(o) == 3 or allow_pairs] for opts in L]
    tot = Counter(); ex = None
    for pick in itertools.product(*choices):
        r = solve_family(set(pick), lim); tot[r] += 1
        if r != 'MAKER' and ex is None: ex = pick
    print(f"H={H} n={n} s={s} assignments={sum(tot.values())} {dict(tot)} distinct_components={len(cache)}")
    if ex: print('non-Maker example:', [sorted(t) for t in ex])
