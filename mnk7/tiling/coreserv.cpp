// coreserv: persistent Maker-win core finder (Maker first) for target families on <= 63 cells.
// Request line:  "maxdepth call_limit k m1 ... mk" (decimal bitmasks).
// Reply:  "MAKER d c m1 ... mc"  (an inclusion-reduced subfamily that Maker still wins within d of her own moves)
//         "BREAKER"              (pairing or Erdos-Selfridge proof found at the root, for the full unbounded game)
//         "NOPROOF d"            (no win within d moves)   |  "LIMIT d" (limit hit while searching depth d)
// Depth-bounded: with d Maker moves left only targets with <= d open cells matter; others are dropped, which makes
// transpositions and the Erdos-Selfridge cut much stronger.  Positions are memoised by a 128-bit hash, so a MAKER
// answer is NOT trusted by itself: certificates are produced separately and checked by check_maker_cert.py.
#include <bits/stdc++.h>
using namespace std; typedef unsigned long long u64; typedef vector<u64> Fam;
static inline int pc(u64 x){ return __builtin_popcountll(x); }
struct K2{u64 a,b; bool operator==(const K2&o)const{return a==o.a&&b==o.b;}};
struct H2{size_t operator()(const K2&k)const{return k.a;}};
static unordered_map<K2,char,H2> memo; static long long calls,LIM; struct Lim{};
static inline u64 mix(u64 x){ x^=x>>30; x*=0xbf58476d1ce4e5b9ULL; x^=x>>27; x*=0x94d049bb133111ebULL; return x^(x>>31); }
static K2 key(const Fam&F,int d,int turn){ u64 a=mix(d*2+turn+77),b=mix(d*2+turn+990001); for(u64 t:F){ a+=mix(t+0x9E3779B97F4A7C15ULL); b+=mix(t*0xD6E8FEB86659FD93ULL+0x1234567);} return {mix(a),b}; }
static void norm(Fam&F){ sort(F.begin(),F.end(),[](u64 a,u64 b){int x=pc(a),y=pc(b);return x!=y?x<y:a<b;}); F.erase(unique(F.begin(),F.end()),F.end());
  size_t k=0; for(size_t i=0;i<F.size();i++){ bool s=false; for(size_t j=0;j<k;j++) if((F[j]&F[i])==F[j]){s=true;break;} if(!s) F[k++]=F[i]; } F.resize(k); }
static int order(const Fam&F,u64*mv){ double s[64]={0}; u64 all=0; for(u64 t:F){ all|=t; double w=ldexp(1.0,-pc(t)); for(u64 c=t;c;c&=c-1) s[__builtin_ctzll(c)]+=w; }
  int n=0; int id[64]; for(u64 c=all;c;c&=c-1) id[n++]=__builtin_ctzll(c); sort(id,id+n,[&](int a,int b){return s[a]!=s[b]? s[a]>s[b]:a<b;}); for(int i=0;i<n;i++) mv[i]=1ULL<<id[i]; return n; }
static bool bk(Fam&F,int d);
static bool mk(Fam&F,int d){            // Maker to move, d Maker moves left; F normalised
  if(++calls>LIM) throw Lim();
  size_t k=0; double w=0; for(u64 t:F){ int c=pc(t); if(c<=1) return true; if(c<=d){ F[k++]=t; w+=ldexp(1.0,-c);} } F.resize(k);
  if(w<0.5) return false;
  K2 q=key(F,d,0); auto it=memo.find(q); if(it!=memo.end()) return it->second;
  u64 mv[64]; int n=order(F,mv); bool r=false; Fam G;
  for(int i=0;i<n&&!r;i++){ G.clear(); for(u64 t:F) G.push_back(t&~mv[i]); norm(G); r=bk(G,d-1); }
  memo[q]=r; return r; }
static bool bk(Fam&F,int d){            // Breaker to move, then d Maker moves
  if(++calls>LIM) throw Lim();
  size_t k=0; double w=0; u64 one=0; int no=0; for(u64 t:F){ int c=pc(t); if(c==1){no++;one|=t;} if(c<=d){ F[k++]=t; w+=ldexp(1.0,-c);} } F.resize(k);
  if(no>=2 && d>=1) return true; if(w<1.0 && !no) return false; if(!k) return false;
  Fam G; if(no==1){ for(u64 t:F) if(!(t&one)) G.push_back(t); return mk(G,d); }
  K2 q=key(F,d,1); auto it=memo.find(q); if(it!=memo.end()) return it->second;
  u64 mv[64]; int n=order(F,mv); bool r=true;
  for(int i=0;i<n&&r;i++){ G.clear(); for(u64 t:F) if(!(t&mv[i])) G.push_back(t); r=mk(G,d); }
  // a Breaker move outside F's live cells is a pass, never better than one of these
  memo[q]=r; return r; }
static bool win(Fam F,int d,long long lim){ if(memo.size()>12000000) memo.clear(); calls=0; LIM=lim; norm(F); try{ return mk(F,d);}catch(Lim&){ return false; } }
static bool pairing(const Fam&F){ int k=F.size(); if(2*k>64) return false; int own[64]; memset(own,-1,sizeof own);
  function<bool(int,u64&)> aug=[&](int t,u64&vis)->bool{ for(u64 c=F[t]&~vis;c;c&=c-1){ int x=__builtin_ctzll(c); vis|=1ULL<<x; if(own[x]<0||aug(own[x],vis)){own[x]=t;return true;} } return false;};
  for(int t=0;t<k;t++) for(int r=0;r<2;r++){ u64 v=0; if(!aug(t,v)) return false; } return true; }
int main(int argc,char**argv){ string line; int H=atoi(argv[1]),n=atoi(argv[2]); Fam W;
  for(int q=4;q<=6;q++) for(int r=0;r+min(q,H)<=H;r++) for(int c=0;c+q<=n;c++){ u64 m=0; for(int i=0;i<min(q,H);i++) for(int j=0;j<q;j++) m|=1ULL<<((r+i)*n+c+j); W.push_back(m); }
  while(getline(cin,line)){ istringstream is(line); int D,k; long long lim; is>>D>>lim>>k; Fam F(k); for(auto&x:F) is>>x; norm(F);
    double w=0; for(u64 t:F) w+=ldexp(1.0,-pc(t)); if(w<0.5||pairing(F)){ puts("BREAKER"); fflush(stdout); continue; }
    // iterate on depth outside, windows inside (small windows first, full tile last): shallow local wins first
    int found=0; bool lm=false; int d=0; if(memo.size()>12000000) memo.clear(); vector<Fam> S; vector<char> dead;
    for(u64 w:W){ Fam X; for(u64 t:F) if(!(t&~w)) X.push_back(t); S.push_back(X); } S.push_back(F); dead.assign(S.size(),0);
    for(d=2;d<=D&&!found;d++){ for(size_t w=0;w<S.size()&&!found;w++){ if(dead[w]) continue; bool full=w+1==S.size();
        double e=0; for(u64 t:S[w]) if(pc(t)<=d) e+=ldexp(1.0,-pc(t)); if(e<0.5) continue; calls=0; LIM=full?lim:min(lim,100000LL);
        try{ Fam G=S[w]; if(mk(G,d)){found=d;F=S[w];} }catch(Lim&){ dead[w]=1; if(full) lm=true; } }
      if(lm&&!found){ bool any=false; for(size_t w=0;w+1<S.size();w++) any|=!dead[w]; if(!any) break; } }
    if(!found){ printf(lm?"LIMIT %d\n":"NOPROOF %d\n",min(d,D)); fflush(stdout); continue; }
    long long used=max(2000LL,calls*3); Fam C; for(u64 t:F) if(pc(t)<=found) C.push_back(t);
    for(int ch=max<int>(1,C.size()/2);;ch/=2){ for(int i=(int)C.size()-1;i>=0;i-=ch){ int lo=max(0,i-ch+1); Fam G(C.begin(),C.begin()+lo); G.insert(G.end(),C.begin()+i+1,C.end()); if(win(G,found,used)) C=G; if(i>(int)C.size()) i=C.size(); } if(ch==1) break; }
    printf("MAKER %d %zu",found,C.size()); for(u64 t:C) printf(" %llu",t); puts(""); fflush(stdout); } }
