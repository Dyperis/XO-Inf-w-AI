# Corner analysis for rectangular H x n block tilings with brick shift s.
# Collects every line whose largest piece has size <= 3 ("low lines") and their options.
import sys, itertools, subprocess
from collections import Counter, defaultdict
from gen2 import lines_traces

def mb(targets, lim):
    cells = sorted(set().union(*targets)); idx = {c:i for i,c in enumerate(cells)}
    assert len(cells) <= 64
    txt = '\n'.join(' '.join(f'0,{idx[c]}' for c in t) for t in targets)
    return subprocess.run(['./mb', '64', str(lim)], input=txt, capture_output=True, text=True).stdout.split()[0]

def low_lines(H, n, s, cap=3):
    return [opts for opts in lines_traces(n, s, H) if max(len(o) for o in opts) <= cap]

if __name__ == '__main__':
    H, n, s = map(int, sys.argv[1:4])
    L = low_lines(H, n, s)
    for opts in L: print(sorted(sorted(o) for o in opts))
