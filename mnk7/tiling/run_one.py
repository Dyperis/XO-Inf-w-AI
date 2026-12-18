import sys, subprocess, time
from collections import Counter
from gen2 import family
H, n, s, lim = map(int, sys.argv[1:5])
F = family(n, s, H)
txt = '\n'.join(' '.join(f'{r},{c}' for r, c in sorted(t)) for t in F)
t0=time.time(); r = subprocess.run(['./mb', str(n), str(lim)], input=txt, capture_output=True, text=True).stdout.strip()
print(f"H={H} n={n} s={s} targets={len(F)} sizes={dict(sorted(Counter(len(t) for t in F).items()))} -> {r} ({time.time()-t0:.0f}s)", flush=True)
