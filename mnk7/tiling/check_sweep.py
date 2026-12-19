# Independent check of one enum_assign sweep: H n s slack certdir
#  1. regenerates the 7-line pieces of the H x n brick tiling (shift s) with its own code (lattice reduction),
#  2. enumerates every line-to-piece assignment (pieces of size >= max(2, max-slack)), keeps the distinct
#     minimal families,
#  3. checks that each such family has a cert file in certdir with exactly that target set, and that every
#     cert is a valid Maker-win strategy (check_maker_cert.check).
import sys, os, itertools, multiprocessing
from check_maker_cert import check
def traces2(H, n, s, K=7):
    # lattice of tile translates: (x,y) -> (x+n, y), (x+s, y+H)
    def reduce(x, y):
        q = y // H; x -= q * s; y -= q * H        # now 0 <= y < H
        p = x // n; x -= p * n                    # now 0 <= x < n
        return (q, p), (y, x)                     # block id, local (row, col)
    lines = set()
    for y0 in range(-K, H + K):
        for x0 in range(-K - abs(s) - n, n + K + abs(s) + n):
            for dx, dy in ((1, 0), (0, 1), (1, 1), (1, -1)):
                cells = [(x0 + t*dx, y0 + t*dy) for t in range(K)]
                if not any(reduce(x, y)[0] == (0, 0) for x, y in cells): continue
                pieces = {}
                for x, y in cells:
                    bid, loc = reduce(x, y); pieces.setdefault(bid, set()).add(loc)
                lines.add(frozenset(frozenset(v) for v in pieces.values()))
    return lines
def _one(p):
    try: check(p); return 0
    except ValueError: return 1
def main():
    H, n, s, slack = map(int, sys.argv[1:5]); d = sys.argv[5]
    L = traces2(H, n, s)
    opts = []
    for o in L:
        m = max(len(x) for x in o); lo = max(2, m - slack)
        opts.append(sorted({sum(1 << (r*n + c) for r, c in x) for x in o if len(x) >= lo}))
    fams = set()
    for pick in itertools.product(*opts):
        F = set(pick); fams.add(frozenset(t for t in F if not any(u != t and u & t == u for u in F)))
    certs = {}
    for fn in os.listdir(d):
        with open(os.path.join(d, fn)) as f: hdr = f.readline().split(); k = int(hdr[2]); T = frozenset(int(f.readline()) for _ in range(k))
        certs[T] = fn
    missing = [F for F in fams if F not in certs]
    with multiprocessing.Pool(int(os.environ.get('NPROC', '1'))) as pool:
        bad = sum(pool.map(_one, [os.path.join(d, fn) for fn in certs.values()], chunksize=16))
    extra = sum(1 for T in certs if T not in fams)
    print(f"check H={H} n={n} s={s} slack={slack}: line_classes={len(L)} families={len(fams)} certs={len(certs)} "
          f"missing={len(missing)} invalid={bad} extra={extra} -> {'ALL MAKER (checked)' if not missing and not bad and not extra else 'NOT ALL CHECKED'}")
if __name__ == '__main__': main()
