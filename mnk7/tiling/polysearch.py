# Local search over polyomino fundamental domains (interlocking tiles) for the K-line tile game.
# usage: polysearch.py K Amin Amax iters seeds lim timeout_s out.jsonl
import sys, json, random, time, poly
from poly import *
K, Amin, Amax, iters, seeds, lim, tmo = map(int, sys.argv[1:8]); out = open(sys.argv[8], 'a'); poly.K = K
lats = [(d1, off, d2) for d2 in range(4, 10) for d1 in range(4, 10) for off in range(0, d1//2+1)
        if Amin <= d1*d2 <= Amax]
tot = Counter(); T0 = time.time()
for (d1, off, d2) in lats:
    L = Lat(d1, off, d2)
    for sd in range(seeds):
        rng = random.Random(1000*sd + 7)
        sc, T = local_search(L, iters, rng, maxspan=12)
        O = line_options(L, T)
        if any(not o for o in O): continue
        for mode in ('max', 'pair'):
            F = family(O) if mode == 'max' else family_pair(O, L.A)[0]
            r = solve(F, L.A, lim, timeout=tmo).split()[0]
            tot[(mode, r)] += 1
            rec = dict(K=K, lat=[d1, off, d2], seed=sd, mode=mode, score=sc, result=r,
                       sizes=dict(sorted(Counter(len(t) for t in F).items())), tile=T, targets=[sorted(t) for t in F])
            out.write(json.dumps(rec) + '\n'); out.flush()
            if r != 'MAKER': print(rec['lat'], sd, mode, sc, rec['sizes'], r, flush=True); print(draw(T), flush=True)
    print('lat', (d1, off, d2), 'done', dict(tot), f'{time.time()-T0:.0f}s', flush=True)
