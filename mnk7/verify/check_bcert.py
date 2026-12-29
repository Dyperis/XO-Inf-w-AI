#!/usr/bin/env python3
"""Independent checker for BCERT_V1 Breaker-win certificates of the 4 x n truncated game (Claude, 2026-12-25).

Shares no code with bcert.cpp.  It rebuilds the target family from the game definition, replays the certificate
from the empty board (Maker moves first) and accepts only if every Maker line of play ends in a verified leaf.

Sound rules used (see ../tiling/BCERT.md):
  * superset targets are dropped (completing a superset completes the subset);
  * Maker moves are enumerated on every cell of union(R); a Maker stone on a cell in no live target is a pass,
    and a pass never helps Maker;
  * a Breaker 'pass' (-1) stands for an arbitrary stone, which never hurts Breaker;
  * leaf Z: no live target; leaf E: Erdos-Selfridge, sum 2^-|A| < 1/2 with Maker to move;
  * leaf P: disjoint pairs of free cells, every live target contains a whole pair (pairing strategy);
    leaf Q: the same, but the checker must find the pairing itself;
  * S: R splits into cell-disjoint components; Breaker answers in the component Maker just played in, so it is
    enough that Breaker wins each component with Maker moving first there.
Usage: check_bcert.py CERT [--corrupt KIND SEED]
"""
import sys, random, hashlib, gzip

def targets(n, one):
    """Truncated 4 x n family: cells (r, c), r = 1..4, c = 1..n, cell index (r-1)*n + (c-1)."""
    cell = lambda r, c: (r - 1) * n + (c - 1)
    lines = []
    for c in range(1, n + 1):                       # columns (vertical 4-lines)
        lines.append([(r, c) for r in range(1, 5)])
    for c0 in range(1, n - 2):                      # both diagonals spanning all 4 rows
        lines.append([(1 + t, c0 + t) for t in range(4)])
        lines.append([(4 - t, c0 + t) for t in range(4)])
    for r in range(1, 5):                           # rows: left end piece, 7-windows, right end piece
        lines.append([(r, c) for c in range(1, 5)])
        for c0 in range(2, n - 6):
            lines.append([(r, c0 + t) for t in range(7)])
        if not one:
            lines.append([(r, c) for c in range(n - 3, n + 1)])
    lines += [[(2, 1), (1, 2)], [(3, 1), (2, 2), (1, 3)], [(2, 1), (3, 2), (4, 3)]]      # left corner specials
    if not one:
        lines += [[(2, n), (1, n - 1)], [(3, n), (2, n - 1), (1, n - 2)], [(2, n), (3, n - 1), (4, n - 2)]]
    out = []
    for L in lines:
        assert all(1 <= r <= 4 and 1 <= c <= n for r, c in L)
        m = 0
        for r, c in L:
            m |= 1 << cell(r, c)
        out.append(m)
    return out

def minimal(fam):
    fam = sorted(set(fam), key=lambda a: (bin(a).count("1"), a))
    keep = []
    for a in fam:
        if not any(a & b == b for b in keep):
            keep.append(a)
    return frozenset(keep)

def bits(x):
    while x:
        low = x & -x
        yield low.bit_length() - 1
        x ^= low

def find_pairing(R):
    """Exhaustive search for disjoint pairs such that every set in R contains one; returns the pairs or None.
    Whatever it returns is re-verified below, so only completeness (not soundness) depends on this search."""
    R = list(R)
    def rec(uncov, used, pairs):
        if not uncov:
            return pairs
        best = None
        for A in uncov:
            fr = A & ~used
            k = bin(fr).count("1")
            if k < 2:
                return None
            if best is None or k < best[0]:
                best = (k, fr)
        cells = list(bits(best[1]))
        for i in range(len(cells)):
            for j in range(i + 1, len(cells)):
                p = (1 << cells[i]) | (1 << cells[j])
                r = rec([A for A in uncov if A & p != p], used | p, pairs + [p])
                if r is not None:
                    return r
        return None
    pairs = rec(R, 0, [])
    if pairs is None:
        return None
    used = 0
    for p in pairs:                     # re-verify: disjoint, and each target contains a pair
        assert p & used == 0 and bin(p).count("1") == 2
        used |= p
    assert all(any(A & p == p for p in pairs) for A in R)
    return pairs

DIGEST = False
PARTIAL = False   # --partial: root (from ROOT=... ./bcert) lists only some Maker moves; each listed one is verified
ROOTS = None      # --roots a,b,..: verify the root node fully but descend only into these root Maker moves
def digest(R):
    """--digest: remember verified (node, residual) pairs by a 128-bit BLAKE2b digest to save memory.
    A collision could only make the checker skip a re-check; probability ~ visits^2 / 2^129."""
    return hashlib.blake2b(b"".join(a.to_bytes(8, "little") for a in sorted(R)), digest_size=16).digest()

def load(path):
    with (gzip.open(path, "rt") if path.endswith(".gz") else open(path)) as f:
        hdr = f.readline().strip()
        assert hdr == "BCERT_V1" or (PARTIAL and hdr == "BCERT_V1 PARTIAL")
        game = f.readline().split()[1]
        n = int(f.readline().split()[1])
        k = int(f.readline().split()[1])
        nodes = [f.readline().rstrip("\n") for _ in range(k)]   # raw lines, parsed when visited (memory)
    return game, n, nodes

def check(game, n, nodes):
    R0 = minimal(targets(n, game == "ONE"))
    U0 = 0
    for a in R0:
        U0 |= a
    seen = set()                   # (node, residual) pairs already verified
    stack = [(0, R0)]
    leaves = 0; skipped = []; done_roots = []
    while stack:
        c, R = stack.pop()
        if not (0 <= c < len(nodes)):
            return False, "bad node index %d" % c
        key = (c, digest(R)) if DIGEST else (c, R)
        if key in seen:
            continue
        seen.add(key)
        if any(bin(a).count("1") <= 1 for a in R):
            return False, "node %d: Maker to move has a target with <=1 free cell" % c
        nd = nodes[c].split()
        if not nd:
            return False, "node %d: empty line" % c
        kind = nd[0]
        U = 0
        for a in R:
            U |= a
        if kind == "Z":
            if R:
                return False, "node %d: Z but %d live targets" % (c, len(R))
            leaves += 1
        elif kind == "E":
            if sum(1 << (64 - bin(a).count("1")) for a in R) >= 1 << 63:
                return False, "node %d: Erdos-Selfridge sum >= 1/2" % c
            leaves += 1
        elif kind == "P":
            k = int(nd[1]); v = list(map(int, nd[2:]))
            if len(v) != 2 * k:
                return False, "node %d: malformed P" % c
            used = 0; pairs = []
            for i in range(k):
                a, b = v[2 * i], v[2 * i + 1]
                p = (1 << a) | (1 << b)
                if a == b or p & used or p & ~U:
                    return False, "node %d: pair (%d,%d) not disjoint/free" % (c, a, b)
                used |= p; pairs.append(p)
            for A in R:
                if not any(A & p == p for p in pairs):
                    return False, "node %d: target %x contains no pair" % (c, A)
            leaves += 1
        elif kind == "S":
            k = int(nd[1]); ch = list(map(int, nd[2:]))
            comps = []                                  # connected components of R (sets sharing a cell)
            for A in sorted(R):
                cells = A; merged = [A]
                rest = []
                for cc in comps:
                    if cc[0] & cells:
                        cells |= cc[0]; merged += cc[1]
                    else:
                        rest.append(cc)
                comps = rest + [(cells, merged)]
            if len(ch) != k or len(comps) != k or k < 2:
                return False, "node %d: S with %d children but %d components" % (c, k, len(comps))
            comps.sort(key=lambda cc: (cc[0] & -cc[0]).bit_length())
            for i in range(k):
                stack.append((ch[i], frozenset(comps[i][1])))
        elif kind == "Q":
            if find_pairing(R) is None:
                return False, "node %d: Q but the checker found no pairing" % c
            leaves += 1
        elif kind == "M":
            k = int(nd[1]); v = list(map(int, nd[2:]))
            if len(v) != 3 * k:
                return False, "node %d: malformed M" % c
            xs = [v[3 * i] for i in range(k)]
            if c == 0 and PARTIAL:
                if len(set(xs)) != k or sum(1 << x for x in xs) & ~U:
                    return False, "root: listed Maker moves not distinct cells of union(R0)"
                done_roots.extend(xs)
            elif len(set(xs)) != k or sum(1 << x for x in xs) != U:
                return False, "node %d: Maker moves listed != union of live targets" % c
            for i in range(k):
                x, y, ch = v[3 * i], v[3 * i + 1], v[3 * i + 2]
                R1 = minimal(a & ~(1 << x) for a in R)
                if any(a == 0 for a in R1):
                    return False, "node %d: Maker completes a target" % c
                U1 = 0
                for a in R1:
                    U1 |= a
                if y == -1:
                    R2 = R1
                else:
                    if not (U1 >> y) & 1:
                        return False, "node %d: Breaker reply %d not a free live cell" % (c, y)
                    R2 = frozenset(a for a in R1 if not (a >> y) & 1)
                if c == 0 and ROOTS is not None and x not in ROOTS:
                    skipped.append(x); continue
                stack.append((ch, R2))
        else:
            return False, "node %d: unknown kind %s" % (c, kind)
    extra = "" if not skipped else "; ONLY root Maker moves %s checked, %d others skipped" % (sorted(ROOTS & set(range(64))), len(skipped))
    if PARTIAL:
        extra += "; PARTIAL certificate: root Maker moves verified %s of %d" % (sorted(done_roots), bin(U0).count("1"))
    return True, "%d node visits, %d leaf checks%s" % (len(seen), leaves, extra)

def corrupt(nodes, kind, seed):
    rng = random.Random(seed)
    idx = [i for i, nd in enumerate(nodes) if nd[:1] == kind[0].upper()]
    i = rng.choice(idx); nd = nodes[i].split()
    if kind == "M":            # change one Breaker reply to a different cell
        j = rng.randrange(int(nd[1])); y = int(nd[3 + 3 * j]); nd[3 + 3 * j] = str((y + 1 + rng.randrange(5)) % (4 * 100))
    elif kind == "Mdrop":      # drop one Maker move
        k = int(nd[1]); j = rng.randrange(k); del nd[2 + 3 * j: 5 + 3 * j]; nd[1] = str(k - 1)
    elif kind == "P":          # drop one pair
        k = int(nd[1]); j = rng.randrange(k); del nd[2 + 2 * j: 4 + 2 * j]; nd[1] = str(k - 1)
    elif kind == "Pswap":      # move one pair endpoint
        j = 2 + rng.randrange(2 * int(nd[1])); nd[j] = str((int(nd[j]) + 1) % 40)
    elif kind == "MtoQ":       # claim a pairing exists at an expanded (non-leaf) node
        nd = ["Q"]
    elif kind == "Mdup":       # point one Breaker reply's child at the root (wrong residual for that node)
        j = rng.randrange(int(nd[1])); nd[4 + 3 * j] = "0"
    elif kind == "E":          # turn an ES leaf into an empty-claim
        nd = ["Z"]
    nodes = list(nodes); nodes[i] = " ".join(nd)
    return nodes, i

if __name__ == "__main__":
    if "--partial" in sys.argv:
        PARTIAL = True; sys.argv.remove("--partial")
    if "--digest" in sys.argv:
        DIGEST = True; sys.argv.remove("--digest")
    for i, a in enumerate(sys.argv):
        if a == "--roots":
            ROOTS = set(map(int, sys.argv[i + 1].split(","))); del sys.argv[i:i + 2]; break
    game, n, nodes = load(sys.argv[1])
    note = ""
    if len(sys.argv) > 2 and sys.argv[2] == "--corrupt":
        nodes, i = corrupt(nodes, sys.argv[3], int(sys.argv[4])); note = " [corrupted %s at node %d]" % (sys.argv[3], i)
    ok, msg = check(game, n, nodes)
    print("%s n=%d nodes=%d: %s (%s)%s" % (game, n, len(nodes), "VALID Breaker win" if ok else "INVALID", msg, note))
    sys.exit(0 if ok else 1)
