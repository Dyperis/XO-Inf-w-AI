a,b,c = 6,4,2
D=[(1,0),(0,1),(1,1)]
doms_fd = [(0,0),(2,1),(3,1),(5,2),(7,2),(10,0)]  # (cell index in a x c box, dir)
cells=[(x,y) for y in range(c) for x in range(a)]
def red(x,y):
    q=y//c; return ((x-q*b)%a, y-q*c)
cover={}   # Z^2 cell -> pair id
pairs=[]
R=40
for x in range(-R,R):
    for y in range(-R,R):
        for i,di in doms_fd:
            if red(x,y)==cells[i]:
                p=(x,y); q=(x+D[di][0],y+D[di][1]); pairs.append((p,q,di))
for p,q,di in pairs:
    for z in (p,q):
        assert z not in cover, ("cell in two pairs", z); cover[z]=1
inner=[(x,y) for x in range(-30,30) for y in range(-30,30)]
assert all(z in cover for z in inner), "cell unpaired"
S={(p,q) for p,q,_ in pairs}
bad=0;n=0
for (x,y) in inner:
    for dx,dy in D:
        w=[(x+t*dx,y+t*dy) for t in range(7)]; n+=1
        if not any((w[t],w[t+1]) in S for t in range(6)): bad+=1
print("windows",n,"uncovered",bad)
# sanity: k=6 must fail
bad6=sum(1 for (x,y) in inner for dx,dy in D if not any(((x+t*dx,y+t*dy),(x+(t+1)*dx,y+(t+1)*dy)) in S for t in range(5)))
print("same pairing with k=6: uncovered",bad6)
