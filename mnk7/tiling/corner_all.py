# For every slack-0 assignment of an H x n (shift s=0) rectangular tiling, build the window families at all four
# tile corners (W1 x W2 windows, reflected into top-left orientation).  Maker-Breaker monotonicity: if Maker wins
# the window family of ANY corner, Maker wins the assignment.  Writes the distinct canonical window families to
# outdir/fam_<i>.txt (one target per line, for ./mb or ./enum_assign) and outdir/assign.txt: for each assignment the
# four family indices (TL TR BL BR).
import sys, itertools, os
from gen2 import lines_traces
def main():
    H, n, s, W1, W2 = map(int, sys.argv[1:6]); out = sys.argv[6]; os.makedirs(out, exist_ok=True)
    assert s == 0
    L = lines_traces(n, s, H)
    fixed, choice = [], []
    for o in L:
        m = max(len(x) for x in o); best = sorted((x for x in o if len(x) == m), key=sorted)
        (fixed.append(best[0]) if len(best) == 1 else choice.append(best))
    refl = {'TL': lambda r, c: (r, c), 'TR': lambda r, c: (r, n-1-c), 'BL': lambda r, c: (H-1-r, c), 'BR': lambda r, c: (H-1-r, n-1-c)}
    win = {k: {f(r, c) for r in range(W1) for c in range(W2)} for k, f in refl.items()}
    fx = {k: [t for t in fixed if t <= w] for k, w in win.items()}
    idx = {}; rows = []
    for pick in itertools.product(*choice):
        row = []
        for k in ('TL', 'TR', 'BL', 'BR'):
            F = set(fx[k]) | {x for x in pick if x <= win[k]}
            F = {t for t in F if not any(u < t for u in F)}
            G = frozenset(frozenset(refl[k](r, c) for r, c in t) for t in F)   # refl is an involution
            if G not in idx: idx[G] = len(idx)
            row.append(idx[G])
        rows.append(row)
    for G, i in idx.items():
        with open(f'{out}/fam_{i}.txt', 'w') as f:
            f.write(f'{W1} {W2}\n')
            for t in sorted(sorted(t) for t in G): f.write(' '.join(f'{r},{c}' for r, c in t) + '\n')
    with open(f'{out}/assign.txt', 'w') as f:
        for r in rows: f.write(' '.join(map(str, r)) + '\n')
    print(f'H={H} n={n} window={W1}x{W2} tie_lines={len(choice)} assignments={len(rows)} distinct_corner_families={len(idx)}')
main()
