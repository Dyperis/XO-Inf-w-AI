import sys
from t3lib import targets, minimal
def live_edges(T,M,B): return minimal([t-M for t in T if not (t&B)])
def key(n,M,B):
    mir=lambda S: frozenset((r,n+1-c) for r,c in S)
    a=(tuple(sorted(M)),tuple(sorted(B))); b=(tuple(sorted(mir(M))),tuple(sorted(mir(B))))
    return min(a,b)
def run(n,prune):
    T=targets(n); support=set(); seen=set()
    def maker_moves(M,B):
        R=live_edges(T,M,B); cells=set().union(*R) if R else set()
        if not prune: return sorted(cells)
        deg={}
        for e in R:
            for c in e: deg[c]=deg.get(c,0)+1
        out=[]; used_priv=set()
        for c in sorted(cells):
            if deg[c]==1:
                e=next(e for e in R if c in e)
                if len(e)>=2:
                    # dominated by another cell of e; keep none of the private cells (Maker prefers a shared cell)
                    if any(deg[d]>1 for d in e): continue
                    # all cells private: keep one representative
                    if e in used_priv: continue
                    used_priv.add(e)
            out.append(c)
        return out
    def after_maker(M,B):
        k=key(n,M,B)
        if k in seen: return
        seen.add(k)
        R=live_edges(T,M,B)
        if any(len(e)==0 for e in R): return
        singles={next(iter(e)) for e in R if len(e)==1}
        if len(singles)>=2: return
        if len(singles)==1:
            B2=B|singles
            R2=live_edges(T,M,B2)
            if not R2: return
            for c in maker_moves(M,B2): after_maker(M|{c},B2)
            return
        support.add(k)
    for c in maker_moves(frozenset(),frozenset()): after_maker(frozenset({c}),frozenset())
    return len(support)
for n in map(int,sys.argv[1:]):
    print(n,"no-prune:",run(n,False),"prune-dominated:",run(n,True))
