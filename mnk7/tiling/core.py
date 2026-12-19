# Shrink a Maker-win family to an inclusion-minimal Maker-win subfamily (Maker wins a subfamily => wins the family).
import sys, subprocess
from collections import Counter
def mbres(n, T, lim=5000000):
    txt = '\n'.join(' '.join(f'{c//n},{c%n}' for c in range(64) if t >> c & 1) for t in T)
    return subprocess.run(['./mb', str(n), str(lim)], input=txt, capture_output=True, text=True).stdout.split()[0]
def core(n, T):
    T = list(T); assert mbres(n, T) == 'MAKER'
    T.sort(key=lambda t: -bin(t).count('1'))   # try dropping big targets first
    i = 0
    while i < len(T):
        U = T[:i] + T[i+1:]
        if mbres(n, U) == 'MAKER': T = U
        else: i += 1
    return T
def show(H, n, T):
    g = [['.']*n for _ in range(H)]
    for t in T:
        for c in range(H*n):
            if t >> c & 1: g[c//n][c%n] = '#' if g[c//n][c%n] == '.' else '*'
    return '\n'.join(''.join(r) for r in g)
if __name__ == '__main__':
    f = sys.argv[1]; L = open(f).read().split('\n'); H, n, k = map(int, L[0].split()); T = [int(x) for x in L[1:1+k]]
    C = core(n, T)
    print(f, 'core size', len(C), Counter(bin(t).count('1') for t in C))
    for t in C: print(' ', sorted((c//n, c%n) for c in range(H*n) if t >> c & 1))
    print(show(H, n, C))
