// mb2: faster Maker-Breaker solver (Maker first) for window families of <= 63 cells.
// Differences from enum_assign's solver: positions are keyed by the NORMALISED residual family (Maker's cells
// deleted from every target, Breaker-hit targets dropped, supersets removed), so transpositions merge much more;
// component splitting (exact rules below); a pairing leaf (b-matching: every residual target gets 2 private cells
// -> Breaker wins by pairing); Erdos-Selfridge cut-offs.
// Component rules (disjoint union G = C1 + ... + Ck):
//   Maker to move : Maker wins G  iff  Maker wins some Ci moving first.
//   Breaker to move: Maker wins G iff  (Maker wins some Ci with Breaker moving first there)
//                                      or (Maker wins at least two Ci moving first).
// Input (stdin): "W1 W2" then one target per line, cells "r,c" (same as corner_gen fam files).
// Usage: ./mb2 call_limit [certfile]   -> prints MAKER/BREAKER/UNKNOWN; with certfile and MAKER writes a strategy
// DAG in the enum_assign / check_maker_cert.py format ("W1 W2 k", targets, then "m b c" lines).
#include <bits/stdc++.h>
using namespace std; typedef unsigned long long u64;
static long long calls=0, LIM; struct Lim{};
static unordered_map<string,char> memo;
static inline int pc(u64 x){ return __builtin_popcountll(x); }
static void normalize(vector<u64>& F){
  sort(F.begin(),F.end(),[](u64 a,u64 b){ int x=pc(a),y=pc(b); return x!=y? x<y : a<b; });
  F.erase(unique(F.begin(),F.end()),F.end());
  vector<u64> G; for(u64 t:F){ bool sup=false; for(u64 u:G) if((u&t)==u){sup=true;break;} if(!sup) G.push_back(t); }
  sort(G.begin(),G.end()); F.swap(G);
}
static string key(const vector<u64>& F,int turn){ string s((char*)F.data(),F.size()*8); s.push_back((char)turn); return s; }
// pairing: each target gets 2 distinct cells, each cell used by at most one target (Kuhn, target capacity 2)
static bool pairing(const vector<u64>& F){
  int k=F.size(); if(2*k>64) return false; int own[64]; memset(own,-1,sizeof own);
  function<bool(int,u64&)> aug=[&](int t,u64& vis)->bool{
    for(u64 c=F[t]&~vis;c;c&=c-1){ int x=__builtin_ctzll(c); vis|=1ULL<<x;
      if(own[x]<0 || aug(own[x],vis)){ own[x]=t; return true; } }
    return false; };
  for(int t=0;t<k;t++) for(int r=0;r<2;r++){ u64 vis=0; if(!aug(t,vis)) return false; }
  return true;
}
// shared pairing (sufficient for Breaker, Maker to move): disjoint cell pairs such that every target contains one.
// DFS over the uncovered target with fewest free cells, pairs ordered by how many uncovered targets they cover;
// node budget PB.  Any pairing found is a valid Breaker strategy (answer each pair partner).
static long long PB=200, pbn;
static bool spair(const vector<u64>& F, u64 used, vector<char>& cov){
  if(++pbn>PB) return false;
  int best=-1, bc=99;
  for(size_t i=0;i<F.size();i++) if(!cov[i]){ int a=pc(F[i]&~used); if(a<bc){bc=a;best=i;} }
  if(best<0) return true; if(bc<2) return false;
  u64 av=F[best]&~used; vector<pair<int,u64>> P;
  for(u64 x=av;x;x&=x-1) for(u64 y=x&(x-1);y;y&=y-1){ u64 pr=(x&-x)|(y&-y); int k=0; for(size_t i=0;i<F.size();i++) if(!cov[i] && (F[i]&pr)==pr) k++; P.push_back({-k,pr}); }
  sort(P.begin(),P.end());
  for(auto& q:P){ u64 pr=q.second; vector<int> ch; for(size_t i=0;i<F.size();i++) if(!cov[i] && (F[i]&pr)==pr){ cov[i]=1; ch.push_back(i); }
    if(spair(F,used|pr,cov)) return true; for(int i:ch) cov[i]=0; if(pbn>PB) return false; }
  return false;
}
static bool sharedPairing(const vector<u64>& F){ vector<char> cov(F.size(),0); pbn=0; return spair(F,0,cov); }
static vector<vector<u64>> components(const vector<u64>& F){
  int k=F.size(); vector<int> comp(k,-1); vector<vector<u64>> out;
  for(int i=0;i<k;i++){ if(comp[i]>=0) continue; int id=out.size(); out.push_back({}); u64 cells=F[i]; comp[i]=id;
    bool grow=true; while(grow){ grow=false; for(int j=0;j<k;j++) if(comp[j]<0 && (F[j]&cells)){ comp[j]=id; cells|=F[j]; grow=true; } }
    for(int j=0;j<k;j++) if(comp[j]==id) out[id].push_back(F[j]); }
  return out;
}
bool solve(vector<u64> F,int turn); // F normalised, no empty target
static vector<u64> afterMaker(const vector<u64>& F,u64 x,bool& won){ vector<u64> G; won=false;
  for(u64 t:F){ u64 r=t&~x; if(!r){won=true;} G.push_back(r);} if(!won) normalize(G); return G; }
static vector<u64> afterBreaker(const vector<u64>& F,u64 x){ vector<u64> G; for(u64 t:F) if(!(t&x)) G.push_back(t); return G; } // stays normalised
static vector<u64> orderMoves(const vector<u64>& F){
  u64 all=0; for(u64 t:F) all|=t; vector<pair<double,u64>> mv;
  for(u64 c=all;c;c&=c-1){ u64 x=c&-c; double s=0; for(u64 t:F) if(t&x) s+=ldexp(1.0,-pc(t)); mv.push_back({-s,x}); }
  sort(mv.begin(),mv.end()); vector<u64> r; for(auto&p:mv) r.push_back(p.second); return r;
}
bool solve(vector<u64> F,int turn){
  if(++calls>LIM) throw Lim();
  if(F.empty()) return false;
  double w=0; u64 ones=0; int nones=0;
  for(u64 t:F){ int k=pc(t); w+=ldexp(1.0,-k); if(k==1 && !(ones&t)){ ones|=t; nones++; } }
  if(turn==0){ if(nones) return true; if(w<0.5) return false; }
  else { if(nones>=2) return true; if(nones==0 && w<1.0) return false; }
  string K=key(F,turn); auto it=memo.find(K); if(it!=memo.end()) return it->second;
  bool r;
  if(turn==1 && nones==1){ r=solve(afterBreaker(F,ones),0); }
  else if(turn==0 && (pairing(F) || sharedPairing(F))) r=false;
  else{
    auto C=components(F);
    if(C.size()>1){
      if(turn==0){ r=false; for(auto&c:C) if(solve(c,0)){ r=true; break; } }
      else{ vector<int> mk; for(size_t i=0;i<C.size();i++) if(solve(C[i],0)) mk.push_back(i);
        r = mk.size()>=2; if(!r) for(int i:mk) if(solve(C[i],1)){ r=true; break; } }
    } else {
      auto mv=orderMoves(F);
      if(turn==0){ r=false; for(u64 x:mv){ bool won; auto G=afterMaker(F,x,won); if(won||solve(G,1)){ r=true; break; } } }
      else{ r=true; for(u64 x:mv) if(!solve(afterBreaker(F,x),0)){ r=false; break; } }
    }
  }
  memo[K]=r; return r;
}
// ---- certificate emission on absolute (m,b) positions, same rules as check_maker_cert.py ----
static vector<u64> T0; static set<pair<u64,u64>> seen; static FILE* cf; static long long nlines=0;
static vector<u64> residual(u64 m,u64 b){ vector<u64> F; for(u64 t:T0) if(!(t&b)) F.push_back(t&~m); normalize(F); return F; }
void emit(u64 m,u64 b){
  if(!seen.insert({m,b}).second) return;
  for(u64 t:T0) if(!(t&b) && pc(t&~m)<=1) return;
  auto F=residual(m,b); u64 pick=0;
  for(u64 x:orderMoves(F)){ bool won; auto G=afterMaker(F,x,won); if(won||solve(G,1)){ pick=x; break; } }
  if(!pick){ fprintf(stderr,"emit: no winning move\n"); exit(2); }
  fprintf(cf,"%llx %llx %d\n",m,b,__builtin_ctzll(pick)); nlines++; m|=pick;
  for(u64 t:T0) if(!(t&b) && (t&~m)==0) return;
  u64 live=0; for(u64 t:T0) if(!(t&b)) live|=t&~m;
  for(u64 c=live;c;c&=c-1) emit(m,b|(c&-c));
}
int main(int argc,char**argv){
  LIM=atoll(argv[1]); if(getenv("PB")) PB=atoll(getenv("PB")); int W1,W2; string line; getline(cin,line); sscanf(line.c_str(),"%d %d",&W1,&W2);
  if(W1*W2>63){ fprintf(stderr,"window too big\n"); return 1; }
  while(getline(cin,line)){ istringstream is(line); string tok; u64 m=0; while(is>>tok){int r,c; sscanf(tok.c_str(),"%d,%d",&r,&c); m|=1ULL<<(r*W2+c);} if(m) T0.push_back(m); }
  vector<u64> F=T0; normalize(F); int res;
  try{ res=solve(F,0)?1:0; }catch(Lim&){ res=2; }
  printf("%s calls=%lld memo=%zu targets=%zu\n",res==1?"MAKER":res==0?"BREAKER":"UNKNOWN",calls,memo.size(),T0.size());
  if(res==1 && argc>2){ cf=fopen(argv[2],"w"); fprintf(cf,"%d %d %zu\n",W1,W2,T0.size()); for(u64 t:T0) fprintf(cf,"%llu\n",t);
    LIM=LLONG_MAX; emit(0,0); fclose(cf); fprintf(stderr,"cert lines=%lld\n",nlines); }
}
