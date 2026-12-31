import sys, random
src, kind, seed, out = sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4]
L = open(src).read().split('\n'); random.seed(seed)
h = next(i for i,l in enumerate(L) if l.startswith('NODES')) + 1
nodes = list(range(h, len(L)))
nodes = [i for i in nodes if L[i]]
def pick(pref):
    c = [i for i in nodes[1:] if L[i].startswith(pref)]
    return random.choice(c)
if kind == 'reply':     # change one Breaker reply to a different cell
    i = pick('M '); t = L[i].split(); k = int(t[1]); j = random.randrange(k)
    y = int(t[3+3*j]); t[3+3*j] = str((y + 1 + random.randrange(38)) % 40); L[i] = ' '.join(t)
elif kind == 'dropmove':  # delete one Maker move entry
    i = pick('M '); t = L[i].split(); k = int(t[1]); j = random.randrange(k)
    del t[2+3*j:5+3*j]; t[1] = str(k-1); L[i] = ' '.join(t)
elif kind == 'child0':    # redirect one child pointer to the root
    i = pick('M '); t = L[i].split(); k = int(t[1]); j = random.randrange(k); t[4+3*j] = '0'; L[i] = ' '.join(t)
elif kind == 'QtoE':
    i = pick('Q'); L[i] = 'E'
elif kind == 'rootmove':  # relabel the root's single Maker move
    t = L[h].split(); t[2] = str((int(t[2]) + 1 + seed) % 40); L[h] = ' '.join(t)
open(out, 'w').write('\n'.join(L))
