import sys
def targets(n):
    T=[]
    def add(v): T.append(frozenset(v))
    for r in range(1,5):
        add([(r,c) for c in range(1,5)]); add([(r,c) for c in range(n-3,n+1)])
        for j in range(2,n-6): add([(r,j+t) for t in range(7)])
    for c in range(1,n+1): add([(r,c) for r in range(1,5)])
    for j in range(1,n-2):
        add([(1+i,j+i) for i in range(4)]); add([(1+i,j+3-i) for i in range(4)])
    add([(2,1),(1,2)]); add([(3,1),(2,2),(1,3)]); add([(2,1),(3,2),(4,3)])
    add([(2,n),(1,n-1)]); add([(3,n),(2,n-1),(1,n-2)]); add([(2,n),(3,n-1),(4,n-2)])
    return set(T)
def minimal(S):
    S=set(S); return frozenset(a for a in S if not any(b<a for b in S))
def residual(n,T,M,B,mode):
    R=[t-M for t in T if not (t&B)]
    R=minimal(R)
    if mode=='plain': return R
    # mode 'dom': also drop private-pair edges etc.? keep simple
    return R
def mirror(n,S): return frozenset(frozenset((r,n+1-c) for r,c in e) for e in S)
def canon(n,S):
    a=S; b=mirror(n,S)
    ka=sorted(tuple(sorted(e)) for e in a); kb=sorted(tuple(sorted(e)) for e in b)
    return min(tuple(ka),tuple(kb))
