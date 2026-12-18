import sys, subprocess
from collections import Counter
from gen2 import family
H=int(sys.argv[3])
for n in map(int, sys.argv[1].split(',')):
    for s in range(n):
        F = family(n, s, H)
        prof = dict(sorted(Counter(len(t) for t in F).items()))
        # mb.cpp indexes r*n+c; works for H rows as long as H*n<=64
        txt = '\n'.join(' '.join(f'{r},{c}' for r, c in sorted(t)) for t in F)
        r = subprocess.run(['./mb', str(n), sys.argv[2]], input=txt, capture_output=True, text=True).stdout.strip()
        print(f"H={H} n={n} s={s} targets={len(F)} sizes={prof} -> {r}", flush=True)
