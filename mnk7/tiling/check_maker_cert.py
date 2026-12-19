# Independent checker for Maker-win strategy DAGs written by enum_assign (Maker moves first).
# File: "H n k", k target bitmasks (decimal), then lines "m b c" (hex, hex, cell) giving Maker's move c
# in Maker-to-move position (m, b).  Check, from the empty position, over all Breaker replies:
#  * a position where Maker has an unhit target with <= 1 free cell is a win (Maker completes it);
#  * otherwise the position must be listed, its move legal, and after it either Maker owns a target,
#    or every live Breaker reply (free cell of an unhit target) leads to a winning position.
# Breaker moves on dead cells are dominated (equivalent to passing, which never helps Breaker), and live
# cells always exist at a Breaker node that is not already lost (else Breaker has hit every target).
import sys
def check(path):
    with open(path) as f: lines = f.read().split('\n')
    H, n, k = map(int, lines[0].split()); T = [int(x) for x in lines[1:1+k]]
    N = H * n; assert all(t and t >> N == 0 for t in T)
    strat = {}
    for ln in lines[1+k:]:
        if not ln.strip(): continue
        m, b, c = ln.split(); strat[(int(m, 16), int(b, 16))] = int(c)
    done = set(); stack = [(0, 0)]
    while stack:
        m, b = stack.pop()
        if (m, b) in done: continue
        done.add((m, b))
        if m & b: raise ValueError('overlap')
        if any(not (t & b) and bin(t & ~m).count('1') <= 1 for t in T): continue
        if (m, b) not in strat: raise ValueError(f'missing position {m:x} {b:x}')
        c = strat[(m, b)]; x = 1 << c
        if not (0 <= c < N) or (m | b) & x: raise ValueError(f'illegal move {c}')
        m2 = m | x
        if any(not (t & b) and (t & ~m2) == 0 for t in T): continue
        live = 0
        for t in T:
            if not (t & b): live |= t & ~m2
        if not live: raise ValueError('Breaker has hit every target')
        while live:
            y = live & -live; live ^= y; stack.append((m2, b | y))
    return len(done)
if __name__ == '__main__':
    bad = 0
    for p in sys.argv[1:]:
        try: r = check(p); ok = True
        except ValueError as e: ok = False; bad += 1; print(p, 'INVALID', e)
    print('checked', len(sys.argv) - 1, 'invalid', bad)
