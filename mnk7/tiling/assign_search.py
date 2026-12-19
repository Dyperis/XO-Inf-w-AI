# Local search over line-to-piece assignments for an H x n block tiling (brick shift s),
# using the Maker-Breaker solver mb (Maker first) as oracle.
# Each line may be assigned any of its pieces of size >= max(3, maxsize-slack) (pairs only if nothing larger).
# Score of a MAKER family = solver calls needed to find the Maker win (bigger = harder for Maker).
# Stops and prints the family if the oracle ever returns BREAKER.
import sys, random, subprocess, time
from collections import Counter
from gen2 import lines_traces
def run_mb(n, T, lim):
    txt = '\n'.join(' '.join(f'{r},{c}' for r, c in sorted(t)) for t in T)
    out = subprocess.run(['./mb', str(n), str(lim)], input=txt, capture_output=True, text=True).stdout.split()
    return out[0], int(out[1].split('=')[1].lstrip('>'))
def main():
    H, n, s, iters, seed, lim, slack, tlimit = map(int, sys.argv[1:9])
    rnd = random.Random(seed)
    L = lines_traces(n, s, H)
    opts = []
    for o in L:
        m = max(len(x) for x in o); lo = max(3, m - slack) if m >= 3 else m
        opts.append([frozenset(x) for x in o if len(x) >= lo])
    free = [i for i, o in enumerate(opts) if len(o) > 1]
    pick = [rnd.randrange(len(o)) for o in opts]
    fam = lambda p: sorted({opts[i][p[i]] for i in range(len(opts))}, key=sorted)
    def score(p):
        r, c = run_mb(n, fam(p), lim)
        return (10**12 if r == 'BREAKER' else c if r == 'MAKER' else 10**11), r
    best, r = score(pick); t0 = time.time(); evals = 1; hist = Counter([r])
    print(f"H={H} n={n} s={s} lines={len(L)} free_lines={len(free)} slack={slack} start={best}", flush=True)
    for it in range(iters):
        if time.time() - t0 > tlimit: break
        q = pick[:]
        for _ in range(rnd.choice([1, 1, 2, 3])):
            i = rnd.choice(free); q[i] = rnd.randrange(len(opts[i]))
        sc, r = score(q); evals += 1; hist[r] += 1
        if sc >= best: pick, best = q, sc
        if r == 'BREAKER':
            print('BREAKER FOUND'); F = fam(q)
            print('\n'.join(' '.join(f'{a},{b}' for a, b in sorted(t)) for t in F)); return
    F = fam(pick)
    print(f"evals={evals} results={dict(hist)} best_calls={best} best_sizes={dict(sorted(Counter(len(t) for t in F).items()))} ({time.time()-t0:.0f}s)", flush=True)
main()
