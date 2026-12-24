// mb3: depth-bounded Maker-win prover (Maker first) for window families of <= 63 cells.  Only ever answers MAKER
// (a proof) or "NO PROOF up to depth D" -- it never claims a Breaker win.  Iterative deepening on d = number of Maker
// moves still allowed.  Soundness of the restrictions (bounded game: Maker must complete a target within d moves):
//  * at a node with d Maker moves left, only targets whose residual has <= d cells can still be completed; a cell in
//    no such target is, for the bounded game, equivalent to a pass;
//  * a Maker pass never helps Maker and a Breaker pass never helps Breaker (Maker-Breaker monotonicity), so Maker
//    only tries cells of live targets, and Breaker's replies only need to range over those cells (if Maker wins
//    against every such reply, she also wins against any other reply, which is no better for Breaker than a pass);
//  * a pairing (b-matching: 2 private cells per residual target) is a Breaker win in the full game -> cut.
// A bounded win is a real win.  The strategy DAG written with a cert file is checked by check_maker_cert.py, which
// enumerates EVERY Breaker reply (not only the restricted ones), so nothing here needs to be trusted.
// Usage: ./mb3 maxdepth call_limit [certfile] < fam_file
#include <bits/stdc++.h>
using namespace std; typedef unsigned long long u64;
static long long calls=0, LIM; struct Lim{};
struct MV{ int win=99, fail=-1; };   // win: proven win with <= win Maker moves; fail: proven no win within fail
static unordered_map<string,MV> memo;
static inline int pc(u64 x){ return __builtin_popcountll(x); }
static void normalize(vector<u64>& F){
  sort(F.begin(),F.end(),[](u64 a,u64 b){ int x=pc(a),y=pc(b); return x!=y? x<y : a<b; });
  F.erase(unique(F.begin(),F.end()),F.end());
  vector<u64> G; for(u64 t:F){ bool sup=false; for(u64 u:G) if((u&t)==u){sup=true;break;} if(!sup) G.push_back(t); }
  sort(G.begin(),G.end()); F.swap(G);
}
static bool pairing(const vector<u64>& F){
  int k=F.size(); if(2*k>64) return false; int own[64]; memset(own,-1,sizeof own);
  function<bool(int,u64&)> aug=[&](int t,u64& vis)->bool{
    for(u64 c=F[t]&~vis;c;c&=c-1){ int x=__builtin_ctzll(c); vis|=1ULL<<x;
      if(own[x]<0 || aug(own[x],vis)){ own[x]=t; return true; } }
    return false; };
  for(int t=0;t<k;t++) for(int r=0;r<2;r++){ u64 vis=0; if(!aug(t,vis)) return false; }
  return true;
}
static vector<u64> orderMoves(const vector<u64>& F,u64 relcells){
  vector<pair<double,u64>> mv;
  for(u64 c=relcells;c;c&=c-1){ u64 x=c&-c; double s=0; for(u64 t:F) if(t&x) s+=ldexp(1.0,-pc(t)); mv.push_back({-s,x}); }
  sort(mv.begin(),mv.end()); vector<u64> r; for(auto&p:mv) r.push_back(p.second); return r;
}
// Maker to move, d Maker moves allowed (d>=1). F normalised, no empty target.
bool mk(const vector<u64>& F,int d);
// Breaker to move, Maker then has d moves.
bool bk(const vector<u64>& F,int d){
  if(++calls>LIM) throw Lim();
  u64 ones=0; int nones=0; u64 rel=0;
  for(u64 t:F){ int k=pc(t); if(k==1 && !(ones&t)){ ones|=t; nones++; } if(k<=d) rel|=t; }
  if(nones>=2) return true;
  if(!rel) return false;
  if(nones==1){ vector<u64> G; for(u64 t:F) if(!(t&ones)) G.push_back(t); return !G.empty() && mk(G,d); }
  string K((char*)F.data(),F.size()*8); K.push_back(1);
  auto& e=memo[K]; if(e.win<=d) return true; if(e.fail>=d) return false;
  bool r=true;
  for(u64 x:orderMoves(F,rel)){ vector<u64> G; for(u64 t:F) if(!(t&x)) G.push_back(t); if(G.empty()||!mk(G,d)){ r=false; break; } }
  auto& e2=memo[K]; if(r) e2.win=min(e2.win,d); else e2.fail=max(e2.fail,d); return r;
}
bool mk(const vector<u64>& F,int d){
  if(++calls>LIM) throw Lim();
  u64 rel=0; for(u64 t:F){ int k=pc(t); if(k==1) return true; if(k<=d) rel|=t; }
  if(!rel) return false;
  string K((char*)F.data(),F.size()*8); K.push_back(0);
  { auto& e=memo[K]; if(e.win<=d) return true; if(e.fail>=d) return false; }
  bool r=false;
  if(pairing(F)){ memo[K].fail=99; return false; }
  for(u64 x:orderMoves(F,rel)){ vector<u64> G; bool won=false; for(u64 t:F){ u64 q=t&~x; if(!q) won=true; G.push_back(q);}
    if(won){ r=true; break; } normalize(G); if(d>1 && bk(G,d-1)){ r=true; break; } }
  auto& e=memo[K]; if(r) e.win=min(e.win,d); else e.fail=max(e.fail,d); return r;
}
static vector<u64> T0; static set<pair<u64,u64>> seen; static FILE* cf; static long long nlines=0; static int DMAX;
void emit(u64 m,u64 b){
  if(!seen.insert({m,b}).second) return;
  for(u64 t:T0) if(!(t&b) && pc(t&~m)<=1) return;
  vector<u64> F; for(u64 t:T0) if(!(t&b)) F.push_back(t&~m); normalize(F);
  u64 pick=0; u64 all=0; for(u64 t:F) all|=t;
  for(int d=1; d<=DMAX && !pick; d++){ u64 rel=0; for(u64 t:F) if(pc(t)<=d) rel|=t;
    for(u64 x:orderMoves(F,rel)){ vector<u64> G; bool won=false; for(u64 t:F){ u64 q=t&~x; if(!q) won=true; G.push_back(q);}
      if(won){ pick=x; break; } normalize(G); if(d>1 && bk(G,d-1)){ pick=x; break; } } }
  if(!pick){ fprintf(stderr,"emit: no winning move\n"); exit(2); }
  fprintf(cf,"%llx %llx %d\n",m,b,__builtin_ctzll(pick)); nlines++; m|=pick;
  for(u64 t:T0) if(!(t&b) && (t&~m)==0) return;
  u64 live=0; for(u64 t:T0) if(!(t&b)) live|=t&~m;
  for(u64 c=live;c;c&=c-1) emit(m,b|(c&-c));
}
int main(int argc,char**argv){
  DMAX=atoi(argv[1]); LIM=atoll(argv[2]); int W1,W2; string line; getline(cin,line); sscanf(line.c_str(),"%d %d",&W1,&W2);
  if(W1*W2>63){ fprintf(stderr,"window too big\n"); return 1; }
  while(getline(cin,line)){ istringstream is(line); string tok; u64 m=0; while(is>>tok){int r,c; sscanf(tok.c_str(),"%d,%d",&r,&c); m|=1ULL<<(r*W2+c);} if(m) T0.push_back(m); }
  vector<u64> F=T0; normalize(F); int found=0, d=1;
  try{ for(d=1; d<=DMAX; d++) if(mk(F,d)){ found=d; break; } }catch(Lim&){}
  if(found) printf("MAKER depth=%d calls=%lld targets=%zu\n",found,calls,T0.size());
  else printf("NOPROOF depth<=%d calls=%lld%s targets=%zu\n",min(d,DMAX),calls,calls>LIM?" (limit)":"",T0.size());
  if(found && argc>3){ cf=fopen(argv[3],"w"); fprintf(cf,"%d %d %zu\n",W1,W2,T0.size()); for(u64 t:T0) fprintf(cf,"%llu\n",t);
    LIM=LLONG_MAX; DMAX=max(DMAX,found+40); emit(0,0); fclose(cf); fprintf(stderr,"cert lines=%lld\n",nlines); }
}
