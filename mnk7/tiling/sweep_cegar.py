# Run cegar.py over all H x n (H,n >= 5, H*n <= maxcells), s = 0..n/2, smallest tiles first, 2 at a time.
# Finished cases (UNSAT/BREAKER) are skipped, so it can be rerun with a larger time limit.  Cores are pooled.
import sys, os, subprocess, json, fcntl
from concurrent.futures import ThreadPoolExecutor
d, TL, MAXC, LIM = sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4]; os.makedirs(d, exist_ok=True)
jobs = sorted((H*n, H, n, s) for H in range(5, 13) for n in range(5, 13) if H*n <= MAXC for s in range(n//2+1))
def run(j):
    _, H, n, s = j; o = f'{d}/r_{H}_{n}_{s}.json'
    if os.path.exists(o) and json.load(open(o))['result'] in ('UNSAT', 'BREAKER'): return
    r = subprocess.run([sys.executable, 'cegar.py', str(H), str(n), str(s), TL, o, '12', LIM], env=dict(os.environ, POOL=f'{d}/pool.jsonl'), capture_output=True, text=True)
    ls = r.stdout.strip().split('\n'); print(ls[-1] if r.returncode == 0 else r.stderr[-500:], flush=True)
with ThreadPoolExecutor(2) as ex: list(ex.map(run, jobs))
