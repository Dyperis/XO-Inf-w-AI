# Oracle-guided local search over polyomino fundamental domains: maximise the depth (Maker moves) of the
# shortest Maker win found by mb3 on the greedy slack-0 family.  A family with no Maker proof up to DMAX is
# passed to mb2 (exact).  usage: polyopt.py K d1 off d2 iters seed budget_s out.jsonl
import sys, json, random, time, poly, subprocess
from poly import *
K, d1, off, d2, iters, seed, budget = map(int, sys.argv[1:8]); out = open(sys.argv[8], 'a'); poly.K = K
L = Lat(d1, off, d2); rng = random.Random(seed); V = L.vecs(); DMAX = 14
def ev(T):
    O = line_options(L, T)
    if any(not o for o in O): return (0, 0), None
    F = family(O)
    if min(len(t) for t in F) < 2: return (0, 0), F
    r = subprocess.run(['./mb3', str(DMAX), '3000000'], input=mb2_text(F, L.A), capture_output=True, text=True).stdout.split()
    if r[0] == 'MAKER': return (int(r[1].split('=')[1]), int(r[2].split('=')[1])), F
    return (99, 0), F
T = rect(L); cur, F = ev(T); best = cur; bestT = T[:]; t0 = time.time(); found = None
for it in range(iters):
    if time.time() - t0 > budget: break
    i = rng.randrange(len(T)); v = rng.choice(V); q = (T[i][0] + v[0], T[i][1] + v[1])
    T2 = T[:]; T2[i] = q
    xs = [p[0] for p in T2]; ys = [p[1] for p in T2]
    if max(xs) - min(xs) >= 12 or max(ys) - min(ys) >= 12 or not connected(T2): continue
    sc, F2 = ev(T2)
    if sc >= cur or rng.random() < 0.05:
        T, cur = T2, sc
        if sc > best:
            best, bestT = sc, T2[:]
            print(it, f'{time.time()-t0:.0f}s', best, flush=True)
    if sc[0] == 99:
        r = solve(F2, L.A, 30000000, timeout=120)
        print('NOPROOF -> mb2:', r, flush=True); print(draw(T2), flush=True)
        out.write(json.dumps(dict(K=K, lat=[d1, off, d2], tile=T2, targets=[sorted(t) for t in F2], mb2=r)) + '\n'); out.flush()
        if r.startswith('BREAKER'): found = T2; break
        cur = (DMAX, 0)
print('END', dict(K=K, lat=[d1, off, d2], seed=seed, best=best, iters=it, found=found is not None), flush=True)
out.write(json.dumps(dict(K=K, lat=[d1, off, d2], seed=seed, best=list(best), tile=bestT, end=True)) + '\n')
print(draw(bestT))
