# CEGAR search over ALL translation-invariant line-to-piece assignments of an H x n brick tiling (shift s), any slack.
# SAT variables: z_p (piece p is a target), y_t (some chosen target is contained in t).
#   every line class: OR z_p over its pieces;  z_p -> y_t for p <= t;  each Maker core C: OR_{t in C} not y_t.
# A core is a target set Maker (first) wins; so is every translate/reflection of it that fits in the tile.
# UNSAT => no translation-invariant assignment of this tiling is a Breaker win.
# Usage: cegar.py H n s time_limit outfile [maxdepth] [call_limit]
import sys, os, fcntl, time, subprocess, json, random
from pysat.solvers import Solver
from check_sweep import traces2
H, n, s, TL = map(int, sys.argv[1:5]); out = sys.argv[5]
D = int(sys.argv[6]) if len(sys.argv) > 6 else 12; LIM = int(sys.argv[7]) if len(sys.argv) > 7 else 3000000
N = H*n; assert N <= 63
bit = lambda r, c: 1 << (r*n+c)
L = [sorted({sum(bit(r, c) for r, c in x) for x in o}, key=lambda m: -bin(m).count('1')) for o in traces2(H, n, s)]
P = sorted({m for o in L for m in o if bin(m).count('1') >= 2})
z = {p: i+1 for i, p in enumerate(P)}; nv = len(P); y = {}
S = Solver('cadical153')
for o in L: S.add_clause([z[m] for m in o if m in z])
def Y(t):
    global nv
    if t in y: return y[t]
    sub = [p for p in P if p & t == p]
    if not sub: y[t] = None; return None
    if len(sub) == 1: y[t] = z[sub[0]]; return y[t]
    nv += 1; y[t] = nv
    for p in sub: S.add_clause([-z[p], nv])
    return nv
def cells(m): return [(i//n, i % n) for i in range(N) if m >> i & 1]
def images(C):
    T = [cells(m) for m in C]; seen = set()
    for k in range(8):
        U = [[((c, r) if k & 4 else (r, c)) for r, c in t] for t in T]
        U = [[(-r if k & 1 else r, -c if k & 2 else c) for r, c in t] for t in U]
        a = min(r for t in U for r, c in t); b = min(c for t in U for r, c in t)
        hh = max(r for t in U for r, c in t)-a; ww = max(c for t in U for r, c in t)-b
        for dr in range(H-hh):
            for dc in range(n-ww):
                I = frozenset(sum(bit(r-a+dr, c-b+dc) for r, c in t) for t in U)
                if I not in seen: seen.add(I); yield I
cores = []; ncl = 0
def add(C):
    global ncl
    cores.append(sorted(C))
    for I in images(C):
        v = [Y(t) for t in I]
        if None in v: continue
        S.add_clause([-x for x in set(v)]); ncl += 1
def norm8(C):      # canonical form of a core under translation + 8 symmetries (cells as (r,c))
    T = [cells(m) for m in C]; best = None
    for k in range(8):
        U = [[((c, r) if k & 4 else (r, c)) for r, c in t] for t in T]
        U = [[(-r if k & 1 else r, -c if k & 2 else c) for r, c in t] for t in U]
        a = min(r for t in U for r, c in t); b = min(c for t in U for r, c in t)
        V = sorted(sorted((r-a, c-b) for r, c in t) for t in U)
        if best is None or V < best: best = V
    return best
add([3, 6])   # two pairs sharing a cell
POOL = os.environ.get('POOL', '/tmp/cg/pool.jsonl'); new = []; npool = 0
if os.path.exists(POOL):
    for ln in open(POOL):
        T = json.loads(ln); hh = max(r for t in T for r, c in t); ww = max(c for t in T for r, c in t)
        if hh < H and ww < n: add([sum(bit(r, c) for r, c in t) for t in T]); npool += 1
        elif ww < H and hh < n: add([sum(bit(c, r) for r, c in t) for t in T]); npool += 1
print(f'  pool cores used: {npool}, clauses {ncl}', flush=True)
srv = subprocess.Popen(['./coreserv', str(H), str(n)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
t0 = time.time(); it = 0; hist = {}; res = 'TIMEOUT'; hard = []; rnd = random.Random(1); extra = {}
while time.time()-t0 < TL:
    # families the core finder could not decide are set aside with a guarded clause and revisited at the end
    if not S.solve(assumptions=[g for g, _ in hard]): 
        if not S.solve(): res = 'UNSAT'
        else: res = f'UNDECIDED-HARD {len(hard)}'
        break
    M = set(S.get_model()); F = {p for p in P if z[p] in M}
    for p in sorted(F, key=lambda p: (bin(p).count('1'), rnd.random())):      # drop redundant targets, small first
        G = F-{p}
        if all(any(m in G for m in o) for o in L if p in o): F = G
    F = [p for p in F if not any(q != p and q & p == q for q in F)]
    srv.stdin.write(f"{D} {LIM} {len(F)} {' '.join(map(str, F))}\n"); srv.stdin.flush()
    r = srv.stdout.readline().split(); it += 1
    if r[0] == 'MAKER':
        hist[int(r[1])] = hist.get(int(r[1]), 0)+1; C = [int(x) for x in r[3:]]; add(C); new.append(norm8(C))
    elif r[0] == 'BREAKER': res = 'BREAKER'; extra['family'] = F; break
    else:
        nv += 1; hard.append((nv, F)); S.add_clause([-nv] + [-z[p] for p in F])
    if it % 200 == 0: print(f'  it={it} clauses={ncl} hard={len(hard)} depth_hist={dict(sorted(hist.items()))} {time.time()-t0:.0f}s', flush=True)
srv.kill()
with open(POOL, 'a') as f:   # one write under a lock: several runs share the pool
    fcntl.flock(f, fcntl.LOCK_EX); f.write(''.join(json.dumps(T)+'\n' for T in new))
json.dump(dict(H=H, n=n, s=s, result=res, cores=cores, hard=[f for _, f in hard], **extra), open(out, 'w'))
print(f'H={H} n={n} s={s} lines={len(L)} pieces={len(P)} -> {res} it={it} clauses={ncl} hard={len(hard)} depth_hist={dict(sorted(hist.items()))} {time.time()-t0:.0f}s', flush=True)
