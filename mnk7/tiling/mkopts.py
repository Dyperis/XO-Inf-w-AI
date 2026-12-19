# Write the option file for enum_assign: lines of an H x n brick tiling (shift s), pieces of size >= max-slack (>=2).
import sys
from gen2 import lines_traces
H, n, s, slack = map(int, sys.argv[1:5])
print(H, n)
for o in lines_traces(n, s, H):
    m = max(len(x) for x in o); lo = max(2, m - slack)
    print(' | '.join(' '.join(f'{r},{c}' for r, c in sorted(x)) for x in sorted(o, key=sorted) if len(x) >= lo))
