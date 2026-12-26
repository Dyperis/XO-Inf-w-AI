// bcert.cpp — Breaker-win solver for the one-ended 4xn game L(n) (and the full 4xn game) that writes a compact
// Breaker certificate with pairing / Erdos-Selfridge leaves.  Claude, 2026-12-25.
// Usage: ./bcert N [one|full] [out.cert] [call_limit]
// Game: Maker moves first.  Position = residual family R = minimal sets {t \ M : t a target, t ∩ B = ∅}.
// Certificate (text):  header lines, then "NODES k", then k node lines, node 0 = root (Maker to move):
//   Z                      R is empty (Breaker has won)
//   E                      Erdos-Selfridge: sum_{A in R} 2^-|A| < 1/2  (Maker to move)
//   P k a1 b1 ... ak bk    pairing: disjoint free pairs, every A in R contains some {ai,bi}
//   Q                      a pairing exists (not stored; the checker must find and verify one itself)
//   S k c1 .. ck           R splits into k cell-disjoint components, ordered by lowest cell; component i -> node ci
//   M k x1 y1 c1 ...       for every cell x of union(R): Maker plays x, Breaker replies y (-1 = pass), go to node c
// Cells are numbered (r-1)*n + (c-1), r = 1..4, c = 1..n.
#include <bits/stdc++.h>
using namespace std; typedef unsigned long long u64;
int n; bool oneEnded; vector<u64> T0;
int id(int r,int c){return (r-1)*n+(c-1);}
u64 Bt(int r,int c){return 1ULL<<id(r,c);}
void add(vector<pair<int,int>> v){u64 m=0;for(auto[r,c]:v)m|=Bt(r,c);T0.push_back(m);}
void build(){
  for(int r=1;r<=4;r++){ add({{r,1},{r,2},{r,3},{r,4}}); if(!oneEnded) add({{r,n-3},{r,n-2},{r,n-1},{r,n}});
    for(int j=2;j<=n-7;j++){vector<pair<int,int>>v;for(int t=0;t<7;t++)v.push_back({r,j+t});add(v);} }
  for(int c=1;c<=n;c++) add({{1,c},{2,c},{3,c},{4,c}});
  for(int j=1;j<=n-3;j++){ add({{1,j},{2,j+1},{3,j+2},{4,j+3}}); add({{1,j+3},{2,j+2},{3,j+1},{4,j}}); }
  add({{2,1},{1,2}}); add({{3,1},{2,2},{1,3}}); add({{2,1},{3,2},{4,3}});
  if(!oneEnded){ add({{2,n},{1,n-1}}); add({{3,n},{2,n-1},{1,n-2}}); add({{2,n},{3,n-1},{4,n-2}}); }
}
typedef vector<u64> Fam;
Fam reduce(Fam f){ sort(f.begin(),f.end(),[](u64 a,u64 b){int pa=__builtin_popcountll(a),pb=__builtin_popcountll(b);return pa!=pb?pa<pb:a<b;});
  f.erase(unique(f.begin(),f.end()),f.end()); Fam r; for(u64 a:f){bool sup=false; for(u64 b:r) if((a&b)==b){sup=true;break;} if(!sup) r.push_back(a);} sort(r.begin(),r.end()); return r; }
Fam makerPlays(const Fam&f,int x){ Fam g; g.reserve(f.size()); u64 X=1ULL<<x; for(u64 a:f) g.push_back(a&~X); return reduce(g); }
Fam breakerPlays(const Fam&f,int y){ if(y<0) return f; Fam g; u64 Y=1ULL<<y; for(u64 a:f) if(!(a&Y)) g.push_back(a); return g; }
struct H{ size_t operator()(const Fam&f)const{ u64 h=1469598103934665603ULL; for(u64 a:f){h^=a; h*=1099511628211ULL; h^=h>>29;} return h; } };
struct Node{ char k; vector<int> d; }; // d: P -> pairs; M -> x,y,child
vector<Node> nodes; unordered_map<Fam,int,H> win; unordered_set<Fam,H> lose; long long calls=0, limit=LLONG_MAX; bool probe=true, split=true; bool aborted=false;
u64 unionOf(const Fam&f){u64 u=0; for(u64 a:f) u|=a; return u;}
bool es(const Fam&f){ // exact: sum 2^(64-|A|) < 2^63
  unsigned __int128 s=0; for(u64 a:f){ int p=__builtin_popcountll(a); s+=((unsigned __int128)1)<<(64-p); } return s < (((unsigned __int128)1)<<63); }
// pairing search
long long pbud, pbudget=4000;
bool pairRec(const Fam&f, vector<char>&cov, u64 used, vector<int>&out){
  if(--pbud<0) return false;
  int best=-1, bc=1e9;
  for(size_t i=0;i<f.size();i++) if(!cov[i]){ u64 fr=f[i]&~used; int c=__builtin_popcountll(fr); if(c<2) return false; int np=c*(c-1)/2; if(np<bc){bc=np;best=i;} }
  if(best<0) return true;
  u64 fr=f[best]&~used;
  for(u64 a=fr;a;a&=a-1){ int i=__builtin_ctzll(a); for(u64 b=a&(a-1);b;b&=b-1){ int j=__builtin_ctzll(b); u64 P=(1ULL<<i)|(1ULL<<j);
      vector<size_t> ch; for(size_t k=0;k<f.size();k++) if(!cov[k] && (f[k]&P)==P){cov[k]=1; ch.push_back(k);}
      out.push_back(i); out.push_back(j);
      if(pairRec(f,cov,used|P,out)) return true;
      out.pop_back(); out.pop_back(); for(size_t k:ch) cov[k]=0; } }
  return false; }
bool findPairing(const Fam&f, vector<int>&out){ vector<char> cov(f.size(),0); pbud=pbudget; out.clear(); return pairRec(f,cov,0,out); }
double wt(const Fam&f,int x){ double w=0; u64 X=1ULL<<x; for(u64 a:f) if(a&X) w+=ldexp(1.0,-__builtin_popcountll(a)); return w; }
u64 rootAllow=0; Fam rootFam; // ROOT=x,y,..: solve only these root Maker moves (partial certificate)
int solveM(const Fam&R); // returns node id or -1 (Maker wins / unknown)
int solveM(const Fam&R){
  if(aborted) return -1;
  if(++calls>limit){aborted=true; return -1;}
  if(R.empty()){ nodes.push_back({'Z',{}}); return nodes.size()-1; }
  for(u64 a:R) if(__builtin_popcountll(a)<=1) return -1;
  auto it=win.find(R); if(it!=win.end()) return it->second;
  if(lose.count(R)) return -1;
  int idn=-1;
  if(es(R)){ nodes.push_back({'E',{}}); idn=nodes.size()-1; }
  else { vector<int> pr; if(findPairing(R,pr)){ nodes.push_back({'P',pr}); idn=nodes.size()-1; } }
  if(idn<0 && split){ // cell-disjoint components: Breaker wins R iff Breaker wins every component (Maker first in each)
    vector<u64> cm; for(u64 a:R){ u64 m=a; vector<u64> keep; for(u64 c:cm){ if(c&m) m|=c; else keep.push_back(c);} keep.push_back(m); cm=keep; }
    if(cm.size()>1){ sort(cm.begin(),cm.end(),[](u64 a,u64 b){return __builtin_ctzll(a)<__builtin_ctzll(b);});
      vector<int> d; for(u64 c:cm){ Fam sub; for(u64 a:R) if(a&c) sub.push_back(a); int ch=solveM(sub); if(aborted) return -1; if(ch<0){ lose.insert(R); return -1; } d.push_back(ch); }
      nodes.push_back({'S',d}); idn=nodes.size()-1; } }
  if(idn<0){
    u64 U=unionOf(R); vector<pair<double,int>> mv; for(u64 a=U;a;a&=a-1){int x=__builtin_ctzll(a); mv.push_back({-wt(R,x),x});} sort(mv.begin(),mv.end());
    vector<int> d; bool ok=true;
    bool atRoot=(rootAllow && R==rootFam);
    for(auto&pm:mv){ int x=pm.second; if(atRoot && !(rootAllow>>x&1)) continue; Fam R1=makerPlays(R,x);
      u64 ones=0; int no=0; for(u64 a:R1) if(__builtin_popcountll(a)==1){ if(!(ones&a)){ones|=a;no++;} }
      if(no>=2){ ok=false; break; }
      vector<int> ys;
      if(no==1) ys.push_back(__builtin_ctzll(ones));
      else { u64 U1=unionOf(R1); if(!U1) ys.push_back(-1); vector<pair<double,int>> by; for(u64 a=U1;a;a&=a-1){int y=__builtin_ctzll(a); by.push_back({-wt(R1,y),y});} sort(by.begin(),by.end()); for(auto&p:by) ys.push_back(p.second); }
      int got=-1, gy=-2;
      if(probe && ys.size()>1) for(int y:ys){ Fam R2=breakerPlays(R1,y); bool bad=false; for(u64 a:R2) if(__builtin_popcountll(a)<=1){bad=true;break;} if(bad) continue;
        auto w2=win.find(R2); if(w2!=win.end()){got=w2->second; gy=y; break;}
        if(R2.empty()||es(R2)){ got=solveM(R2); gy=y; break; }
        vector<int> pr; long long sv=pbud; if(findPairing(R2,pr)){ got=solveM(R2); gy=y; break; } }
      if(got<0) for(int y:ys){ Fam R2=breakerPlays(R1,y); int c=solveM(R2); if(aborted) return -1; if(c>=0){got=c; gy=y; break;} }
      if(got<0){ ok=false; break; }
      d.push_back(x); d.push_back(gy); d.push_back(got);
    }
    if(!ok){ lose.insert(R); return -1; }
    nodes.push_back({'M',d}); idn=nodes.size()-1;
  }
  win[R]=idn; return idn;
}
int main(int argc,char**argv){
  n=atoi(argv[1]); oneEnded=(argc<=2||string(argv[2])=="one"); string out=argc>3?argv[3]:""; if(argc>4) limit=atoll(argv[4]); if(getenv("NOPROBE")) probe=false; if(getenv("NOSPLIT")) split=false; if(getenv("PBUD")) pbudget=atoll(getenv("PBUD"));
  build(); Fam R=reduce(T0);
  auto t0=chrono::steady_clock::now(); if(getenv("ROOT")){ string r=getenv("ROOT"); stringstream ss(r); string t; while(getline(ss,t,',')) rootAllow|=1ULL<<stoi(t); rootFam=R; }
  int root=solveM(R);
  double s=chrono::duration<double>(chrono::steady_clock::now()-t0).count();
  printf("n=%d %s targets=%zu result=%s calls=%lld nodes=%zu memo=%zu/%zu %.1fs\n",n,oneEnded?"one-ended":"full",R.size(),
    aborted?"UNKNOWN":(root>=0?"BREAKER":"MAKER"),calls,nodes.size(),win.size(),lose.size(),s);
  if(root<0||out.empty()) return 0;
  // extract reachable nodes, renumber so root = 0
  // identical leaves (same kind and same pair list) are merged: the checker re-verifies a node for every residual
  map<pair<char,vector<int>>,int> leafRep; vector<int> rep(nodes.size());
  bool qleaf=getenv("QLEAF")!=nullptr; // Q = "a pairing exists" (the checker must find one itself)
  if(qleaf) for(auto&nd:nodes) if(nd.k=='P'){ nd.k='Q'; nd.d.clear(); }
  for(size_t i=0;i<nodes.size();i++){ if(nodes[i].k=='M'||nodes[i].k=='S') rep[i]=i; else { vector<int> d=nodes[i].d;
      auto it=leafRep.emplace(make_pair(nodes[i].k,d),(int)i).first; rep[i]=it->second; } }
  vector<int> ren(nodes.size(),-1), order; root=rep[root]; ren[root]=0; order.push_back(root);
  for(size_t i=0;i<order.size();i++){ Node&nd=nodes[order[i]]; if(nd.k=='M') for(size_t j=0;j<nd.d.size();j+=3){int c=rep[nd.d[j+2]]; nd.d[j+2]=c; if(ren[c]<0){ren[c]=order.size(); order.push_back(c);} }
    if(nd.k=='S') for(size_t j=0;j<nd.d.size();j++){int c=rep[nd.d[j]]; nd.d[j]=c; if(ren[c]<0){ren[c]=order.size(); order.push_back(c);} } }
  FILE*f=fopen(out.c_str(),"w"); fprintf(f,"BCERT_V1%s\nGAME",rootAllow?" PARTIAL":""); fprintf(f,"  %s\nN %d\nNODES %zu\n",oneEnded?"ONE":"FULL",n,order.size());
  long long cnt[4]={0,0,0,0};
  for(int o:order){ Node&nd=nodes[o];
    if(nd.k=='Z'){fprintf(f,"Z\n");cnt[0]++;} else if(nd.k=='E'){fprintf(f,"E\n");cnt[1]++;}
    else if(nd.k=='S'){fprintf(f,"S %zu",nd.d.size()); for(int c:nd.d) fprintf(f," %d",ren[c]); fprintf(f,"\n");cnt[3]++;}
    else if(nd.k=='Q'){fprintf(f,"Q\n");cnt[2]++;}
    else if(nd.k=='P'){fprintf(f,"P %zu",nd.d.size()/2); for(int v:nd.d) fprintf(f," %d",v); fprintf(f,"\n");cnt[2]++;}
    else { fprintf(f,"M %zu",nd.d.size()/3); for(size_t j=0;j<nd.d.size();j+=3) fprintf(f," %d %d %d",nd.d[j],nd.d[j+1],ren[nd.d[j+2]]); fprintf(f,"\n");cnt[3]++;} }
  fclose(f); printf("cert %s: %zu nodes (Z %lld, E %lld, P %lld, M %lld)\n",out.c_str(),order.size(),cnt[0],cnt[1],cnt[2],cnt[3]);
}
