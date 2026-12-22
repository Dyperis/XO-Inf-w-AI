# Independent check of the corner-window result for H x n rectangular tilings (shift 0), slack-0 assignments.
# Does NOT use gen2.py / corner_all.py / any window logic.  For every assignment of each 7-line to one of its
# largest pieces (lines rebuilt by check_sweep.traces2, separate lattice-reduction code), it demands a certificate
# T (a Maker-win strategy DAG, validated by check_maker_cert.check) and one of the 4 corner placements p of T's
# window into the tile such that every target of p(T) contains a target of the assignment's family F.
# Then Maker wins F (completing p(t) completes some f subset of it), i.e. the assignment is not a Breaker win.
# Usage: python3 check_corner.py H n certfile...   or   python3 check_corner.py H n -s S certfile...
# Placements: the 4 reflections of the cert window, at the 4 tile corners (s=0); with -s, every translation of the
# window along the top and bottom tile edges (no reflection).
import sys, itertools
from check_sweep import traces2
from check_maker_cert import check
def main():
    H, n = map(int, sys.argv[1:3]); files = sys.argv[3:]; S = 0; gen = False
    if files and files[0] == '-s': S = int(files[1]); files = files[2:]; gen = True
    certs = []
    for p in files:
        try: check(p)
        except ValueError as e: print(p, 'INVALID cert:', e); continue
        with open(p) as f: W1, W2, k = map(int, f.readline().split()); T = [int(f.readline()) for _ in range(k)]
        if W1 > H or W2 > n: print(p, 'window larger than tile, skipped'); continue
        cells = [frozenset(divmod(c, W2) for c in range(W1*W2) if t >> c & 1) for t in T]
        if gen: places = [(f'{r0},{c0}', (lambda r0, c0: lambda r, c: (r0 + r, c0 + c))(r0, c0))
                          for r0 in sorted({0, H - W1}) for c0 in range(n - W2 + 1)]
        else: places = (('TL', lambda r, c: (r, c)), ('TR', lambda r, c: (r, n-1-c)),
                        ('BL', lambda r, c: (H-1-r, c)), ('BR', lambda r, c: (H-1-r, n-1-c)))
        for name, fn in places:
            P = [frozenset(fn(r, c) for r, c in t) for t in cells]
            certs.append((p, name, P, frozenset().union(*P)))
    L = traces2(H, n, S)
    fixed, choice = [], []
    for o in L:
        m = max(len(x) for x in o); best = [x for x in o if len(x) == m]
        (fixed.append(best[0]) if len(best) == 1 else choice.append(best))
    pre = [[f for f in fixed if f <= U] for (_, _, _, U) in certs]
    covered = 0; uncovered = []; used = {}
    for pick in itertools.product(*choice):
        ok = False
        for ci, (p, name, P, U) in enumerate(certs):
            Fw = pre[ci] + [f for f in pick if f <= U]
            if all(any(f <= t for f in Fw) for t in P): ok = True; used[(p, name)] = used.get((p, name), 0) + 1; break
        if ok: covered += 1
        else: uncovered.append(pick)
    print(f'check_corner H={H} n={n} s={S}: line_classes={len(L)} tie_lines={len(choice)} assignments={covered+len(uncovered)} '
          f'covered={covered} uncovered={len(uncovered)} valid_cert_placements={len(certs)} -> '
          f"{'ALL MAKER (checked)' if not uncovered and certs else 'NOT ALL COVERED'}")
main()
