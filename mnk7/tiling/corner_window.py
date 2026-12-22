# Corner-window test for rectangular H x n block tilings (brick shift s), slack-0 (max-piece) assignments.
# Maker-Breaker monotonicity: if Maker (first) wins a SUBfamily, Maker wins the family.  For every slack-0
# assignment we keep only the targets lying inside a W1 x W2 window at the tile's top-left corner and solve that.
# If Maker wins every distinct window family, NO slack-0 assignment of this tiling is a Breaker win.
# Usage: python3 corner_window.py H n s W1 W2 [corner]   corner in TL,TR,BL,BR (default TL)
# Prints the distinct window families as option files for enum_assign (one target per line) into stdout-dir.
import sys, itertools, os
from gen2 import lines_traces
def window_families(H, n, s, W1, W2, corner='TL'):
    L = lines_traces(n, s, H)
    rows = range(0, W1) if corner[0] == 'T' else range(H - W1, H)
    cols = range(0, W2) if corner[1] == 'L' else range(n - W2, n)
    win = {(r, c) for r in rows for c in cols}
    fixed, choice = [], []
    for o in L:
        m = max(len(x) for x in o); best = [x for x in o if len(x) == m]
        if len(best) == 1: fixed.append(best[0])
        else: choice.append(best)
    # a subset of a window target lies in the window, so restricting first and removing supersets
    # inside the window gives the same result as removing supersets in the whole family.
    fixed = [t for t in fixed if t <= win]
    choice = [[x if x <= win else None for x in b] for b in choice]
    choice = [sorted(set(b), key=lambda x: (x is None, sorted(x) if x else [])) for b in choice if any(x is not None for x in b)]
    fams = set()
    for pick in itertools.product(*choice):
        F = set(fixed) | {x for x in pick if x is not None}
        fams.add(frozenset(t for t in F if not any(u < t for u in F)))
    r0, c0 = min(rows), min(cols)
    return [sorted(sorted((r - r0, c - c0) for r, c in t) for t in G) for G in fams], len(choice)
if __name__ == '__main__':
    H, n, s, W1, W2 = map(int, sys.argv[1:6]); corner = sys.argv[6] if len(sys.argv) > 6 else 'TL'
    fams, nc = window_families(H, n, s, W1, W2, corner)
    out = sys.argv[7] if len(sys.argv) > 7 else 'win_opts'; os.makedirs(out, exist_ok=True)
    for i, G in enumerate(sorted(fams)):
        with open(f'{out}/fam_{i}.txt', 'w') as f:
            f.write(f'{W1} {W2}\n')
            for t in G: f.write(' '.join(f'{r},{c}' for r, c in t) + '\n')
    print(f'H={H} n={n} s={s} window={W1}x{W2} corner={corner} tie_lines={nc} distinct_window_families={len(fams)}')
