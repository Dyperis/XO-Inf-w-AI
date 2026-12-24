# Greedy cover driver: for every assignment in dir/assign.txt find one window family that is a Maker win
# (./enum_assign with a call limit; writes a certificate dir/cert_<fam>.txt).  Families with more small targets tried first.
# Usage: python3 solve_cover.py dir call_limit [mb2]   (mb2: use the faster ./mb2 solver instead of ./enum_assign)
import sys, subprocess, os, tempfile, shutil
d, lim = sys.argv[1], sys.argv[2]; MB2 = len(sys.argv) > 3 and sys.argv[3] == 'mb2'
E = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'mb2' if MB2 else 'enum_assign')
res = {}
def score(i):
    L = open(f'{d}/fam_{i}.txt').read().split('\n')[1:]
    return -sum(2.0 ** -len(l.split()) for l in L if l.strip())
def solve(i):
    if i in res: return res[i]
    t = tempfile.mkdtemp()
    with open(f'{d}/fam_{i}.txt') as f: inp = f.read()
    if MB2:
        out = subprocess.run([E, lim, f'{t}/cert_0.txt'], input=inp, capture_output=True, text=True).stdout
        r = out.split()[0]
    else:
        out = subprocess.run([E, lim, t], input=inp, capture_output=True, text=True).stdout.split('\n')[-2]
        r = 'MAKER' if 'MAKER=1' in out else 'BREAKER' if 'BREAKER=1' in out else 'UNKNOWN'
    if r == 'MAKER': shutil.move(f'{t}/cert_0.txt', f'{d}/cert_{i}.txt')
    shutil.rmtree(t, ignore_errors=True); res[i] = r
    print(f'fam {i}: {r}', flush=True); return r
unc = 0; A = [list(map(int, l.split())) for l in open(f'{d}/assign.txt')]
for a in A:
    if any(res.get(i) == 'MAKER' for i in a): continue
    if not any(solve(i) == 'MAKER' for i in sorted(a, key=score)): unc += 1
print(f'{d}: assignments={len(A)} uncovered={unc} solved={len(res)} maker={sum(v=="MAKER" for v in res.values())}')
