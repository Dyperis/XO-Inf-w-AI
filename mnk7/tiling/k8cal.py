# calibration: the same pipeline with K=8 (known draw). rectangles H x n (brick shift s), area <= 63.
import sys, poly, time
from poly import *
poly.K = int(sys.argv[1]) if len(sys.argv) > 1 else 8
lim = int(sys.argv[2]) if len(sys.argv) > 2 else 2000000
res = Counter()
for H in range(2, 10):
    for n in range(2, 10):
        if H*n > 63: continue
        for s in range(0, n//2+1):
            L = Lat(n, s, H); O = line_options(L, rect(L))
            if any(not o for o in O): continue   # some line has only 1-cell pieces: Maker wins trivially
            for mode in ('max', 'pair'):
                F = family(O) if mode == 'max' else family_pair(O, L.A)[0]
                if min(len(t) for t in F) < 2: continue
                t0 = time.time(); r = solve(F, L.A, lim, timeout=60).split()[0] if F else 'EMPTY'
                res[(mode, r)] += 1
                if r != 'MAKER': print(poly.K, H, n, s, mode, dict(sorted(Counter(len(t) for t in F).items())), r, f"{time.time()-t0:.1f}s", flush=True)
print(poly.K, dict(res))
