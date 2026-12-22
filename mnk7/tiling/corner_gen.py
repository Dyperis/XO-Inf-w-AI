# Window families for H x n brick tilings with any shift s (slack-0 assignments).  Windows W1 x W2 placed along the
# top and bottom edges at every column offset (this includes all four corners and the T-junctions).  Families are
# canonical up to translation.  Maker-Breaker monotonicity: Maker winning ANY window family of an assignment means
# Maker wins that assignment.  Writes outdir/fam_<i>.txt and outdir/assign.txt (per assignment: the family indices).
import sys, itertools, os
from gen2 import lines_traces
def main():
    H, n, s, W1, W2 = map(int, sys.argv[1:6]); out = sys.argv[6]; os.makedirs(out, exist_ok=True)
    L = lines_traces(n, s, H)
    fixed, choice = [], []
    for o in L:
        m = max(len(x) for x in o); best = sorted((x for x in o if len(x) == m), key=sorted)
        (fixed.append(best[0]) if len(best) == 1 else choice.append(best))
    pl = [(r0, c0) for r0 in sorted({0, H - W1}) for c0 in range(0, n - W2 + 1)]
    win = [frozenset((r0 + r, c0 + c) for r in range(W1) for c in range(W2)) for r0, c0 in pl]
    fx = [[t for t in fixed if t <= w] for w in win]
    rel = [[j for j, b in enumerate(choice) if any(x <= w for x in b)] for w in win]
    idx = {}; rows = []
    for pick in itertools.product(*choice):
        row = set()
        for k, (r0, c0) in enumerate(pl):
            F = set(fx[k]) | {pick[j] for j in rel[k] if pick[j] <= win[k]}
            F = {t for t in F if not any(u < t for u in F)}
            G = frozenset(frozenset((r - r0, c - c0) for r, c in t) for t in F)
            if G not in idx: idx[G] = len(idx)
            row.add(idx[G])
        rows.append(sorted(row))
    for G, i in idx.items():
        with open(f'{out}/fam_{i}.txt', 'w') as f:
            f.write(f'{W1} {W2}\n')
            for t in sorted(sorted(t) for t in G): f.write(' '.join(f'{r},{c}' for r, c in t) + '\n')
    with open(f'{out}/assign.txt', 'w') as f:
        for r in rows: f.write(' '.join(map(str, r)) + '\n')
    print(f'H={H} n={n} s={s} window={W1}x{W2} tie_lines={len(choice)} assignments={len(rows)} distinct_window_families={len(idx)}')
main()
